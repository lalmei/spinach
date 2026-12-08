#include <spinach/dirac.hpp>
#include <spinach/symbols.hpp>
#include <spinach/tensor.hpp>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <variant>

namespace spinach {
namespace {

void validate_label(const std::string &label, DiracKind kind) {
  if (label.empty() || label.find(',') != std::string::npos)
    throw std::invalid_argument(
        "Dirac labels must be nonempty and exclude comma");
  if (kind == DiracKind::Slash && label.find(':') != std::string::npos)
    throw std::invalid_argument("momentum labels must exclude colon");
}

// IDs encode the kind and label together. A momentum and index may have the
// same spelling without participating in an Einstein contraction.
using Word = std::vector<std::size_t>;

// Factor IDs keep the pairing path and the monomial keys independent of
// GiNaC's expression containers. Equal IDs commute inside a monomial.
using FactorId = std::uint32_t;
using Monomial = std::vector<FactorId>;
constexpr FactorId zero = 0, one = 1, minus_one = 2;

struct MonomialHash {
  std::size_t operator()(const Monomial &factors) const noexcept {
    std::size_t hash = 0;
    for (auto id : factors)
      hash = hash * 1000003 + id;
    return hash;
  }
};

// Convert once per signed word weight, before the pairing recursion.
struct Contribution {
  GiNaC::ex exact;
  std::optional<long> integer;

  explicit Contribution(const GiNaC::ex &weight) : exact(weight) {
    const auto &number = GiNaC::ex_to<GiNaC::numeric>(weight);
    static const GiNaC::numeric low(std::numeric_limits<long>::min());
    static const GiNaC::numeric high(std::numeric_limits<long>::max());
    if (number.is_integer() && number.compare(low) >= 0 &&
        number.compare(high) <= 0)
      integer = number.to_long();
  }
};

class CoefficientSum {
public:
  explicit CoefficientSum(const Contribution &term) {
    if (term.integer)
      value_ = *term.integer;
    else
      value_ = term.exact;
  }

  void add(const Contribution &term) {
    if (auto *small = std::get_if<long>(&value_)) {
      if (term.integer) {
        const long increment = *term.integer;
        if ((increment >= 0 &&
             *small <= std::numeric_limits<long>::max() - increment) ||
            (increment < 0 &&
             *small >= std::numeric_limits<long>::min() - increment)) {
          *small += increment;
          return;
        }
      }
      value_ = GiNaC::ex(*small) + term.exact;
    } else {
      std::get<GiNaC::ex>(value_) += term.exact;
    }
  }

  GiNaC::ex exact() const {
    if (const auto *small = std::get_if<long>(&value_))
      return GiNaC::ex(*small);
    return std::get<GiNaC::ex>(value_);
  }

private:
  std::variant<long, GiNaC::ex> value_;
};

class MonomialSum {
public:
  FactorId intern(const GiNaC::ex &atom) {
    if (atom.is_zero())
      return zero;
    if (atom.is_equal(1))
      return one;
    if (atom.is_equal(-1))
      return minus_one;
    if (atoms_.size() >= std::numeric_limits<FactorId>::max())
      throw std::length_error("too many distinct Dirac factors");
    auto [it, added] = ids_.try_emplace(atom, atoms_.size());
    if (added) {
      atoms_.push_back(atom);
      if (!GiNaC::is_a<GiNaC::symbol>(atom))
        expand_output_ = true;
    }
    return it->second;
  }

  // For one word of distinct generators, every perfect matching gives
  // a distinct monomial. Its pairing factors have unit exponent. Store
  // these fixed-width records contiguously and skip the hash table.
  void use_unique_pairings(std::size_t width) { unique_width_ = width; }

  void append(const Monomial &path, const Contribution &coefficient) {
    if (unique_width_) {
      unique_factors_.insert(unique_factors_.end(), path.begin(), path.end());
      unique_coefficients_.push_back(coefficient.exact);
      return;
    }
    Monomial key(path);
    std::sort(key.begin(), key.end());
    auto [it, added] = terms_.try_emplace(std::move(key), coefficient);
    if (!added)
      it->second.add(coefficient);
  }

  GiNaC::ex finish() const {
    GiNaC::epvector terms;
    terms.reserve(terms_.size() + unique_coefficients_.size());
    GiNaC::ex constant = 0;
    const GiNaC::ex unit = 1;
    if (unique_width_) {
      auto id = unique_factors_.begin();
      for (const auto &weight : unique_coefficients_) {
        GiNaC::epvector factors;
        factors.reserve(unique_width_);
        for (std::size_t j = 0; j < unique_width_; ++j)
          factors.emplace_back(atoms_[*id++], unit);
        terms.emplace_back(GiNaC::dynallocate<GiNaC::mul>(std::move(factors)),
                           weight);
      }
      return GiNaC::dynallocate<GiNaC::add>(std::move(terms), constant);
    }
    GiNaC::exvector general;
    if (expand_output_)
      general.reserve(terms_.size() + 1);
    for (const auto &[key, sum] : terms_) {
      const auto coefficient = sum.exact();
      if (coefficient.is_zero())
        continue;
      if (key.empty()) {
        constant += coefficient;
        continue;
      }
      if (expand_output_) {
        // Calling code may supply a composite dimension or scalar weight.
        GiNaC::exvector product;
        product.reserve(key.size() + 1);
        for (auto id : key)
          product.push_back(atoms_[id]);
        product.push_back(coefficient);
        general.emplace_back(GiNaC::dynallocate<GiNaC::mul>(product));
      } else {
        GiNaC::epvector factors;
        factors.reserve(key.size());
        for (auto i = key.begin(); i != key.end();) {
          auto end =
              std::find_if(i + 1, key.end(), [&](auto id) { return id != *i; });
          factors.emplace_back(
              atoms_[*i], end - i == 1
                              ? unit
                              : GiNaC::ex(static_cast<unsigned long>(end - i)));
          i = end;
        }
        terms.emplace_back(GiNaC::dynallocate<GiNaC::mul>(std::move(factors)),
                           coefficient);
      }
    }
    if (expand_output_) {
      general.push_back(constant);
      return GiNaC::ex(GiNaC::dynallocate<GiNaC::add>(general)).expand();
    }
    return GiNaC::dynallocate<GiNaC::add>(std::move(terms), constant);
  }

private:
  std::vector<GiNaC::ex> atoms_{0, 1, -1};
  std::map<GiNaC::ex, FactorId, GiNaC::ex_is_less> ids_;
  std::unordered_map<Monomial, CoefficientSum, MonomialHash> terms_;
  bool expand_output_ = false;
  std::size_t unique_width_ = 0;
  Monomial unique_factors_;
  GiNaC::exvector unique_coefficients_;
};

class Trace {
public:
  explicit Trace(const GiNaC::ex &dimension, bool single_word = true)
      : dimension_(dimension), single_word_(single_word) {}

  void set_frame(const std::array<std::string, 4> &frame) {
    for (std::size_t i = 0; i < frame.size(); ++i)
      for (std::size_t j = i; j < frame.size(); ++j) {
        auto labels = std::minmax(frame[i], frame[j]);
        frame_products_[labels] = i == j ? (i == 0 ? 1 : -1) : 0;
      }
  }

  void accumulate(const std::vector<GammaFactor> &input,
                  const GiNaC::ex &weight) {
    Word word;

    std::map<std::size_t, unsigned> index_counts;
    bool pending_gamma5 = false;
    int sign = 1;
    for (const auto &factor : input) {
      if (factor.kind == DiracKind::Gamma5) {
        if (!factor.label.empty())
          throw std::invalid_argument("gamma5 takes no label");
        pending_gamma5 = !pending_gamma5;
        continue;
      }
      if (factor.kind != DiracKind::Index && factor.kind != DiracKind::Slash)
        throw std::invalid_argument("invalid Dirac factor kind");
      validate_label(factor.label, factor.kind);
      if (pending_gamma5)
        sign = -sign;
      const auto [it, inserted] = ids_.emplace(
          std::make_pair(factor.kind, factor.label), factors_.size());
      if (inserted)
        factors_.push_back(factor);
      const auto id = it->second;
      if (is_index(id) && ++index_counts[id] > 2)
        throw std::invalid_argument("Lorentz index occurs more than twice: " +
                                    factor.label);
      word.push_back(id);
    }
    if (pending_gamma5)
      throw std::invalid_argument(
          "unpaired gamma5 requires a different dimensional prescription");
    if (weight.is_zero() || word.size() % 2)
      return;
    Monomial product;
    GiNaC::ex coefficient = sign * 4;
    GiNaC::ex base = weight;
    if (GiNaC::is_a<GiNaC::numeric>(base)) {
      coefficient *= base;
      base = 1;
    } else if (GiNaC::is_a<GiNaC::mul>(base)) {
      const auto last = base.op(base.nops() - 1);
      if (GiNaC::is_a<GiNaC::numeric>(last)) {
        coefficient *= last;
        base /= last;
      }
    }
    if (!base.is_equal(1))
      product.push_back(sum_.intern(base));
    if (single_word_ && !word.empty() && frame_products_.empty() &&
        product.empty() && word.size() == ids_.size())
      sum_.use_unique_pairings(word.size() / 2);
    emit(word, false, product, Contribution(coefficient),
         Contribution(-coefficient));
  }

  GiNaC::ex finish() const { return sum_.finish(); }

private:
  bool is_index(std::size_t id) const {
    return factors_[id].kind == DiracKind::Index;
  }

  FactorId pair_factor(std::size_t a, std::size_t b) {
    auto key = std::minmax(a, b);
    const auto found = pairs_.find(key);
    if (found != pairs_.end())
      return found->second;
    const auto &first = factors_[a].label;
    const auto &second = factors_[b].label;
    const auto labels = std::minmax(first, second);
    GiNaC::ex value;
    if (is_index(a) && is_index(b))
      value = a == b ? dimension_ : metric(labels.first, labels.second);
    else if (!is_index(a) && !is_index(b)) {
      const auto frame = frame_products_.find(labels);
      value = frame == frame_products_.end() ? dot(labels.first, labels.second)
                                             : GiNaC::ex(frame->second);
    } else
      value = is_index(a) ? indexed_momentum(second, first)
                          : indexed_momentum(first, second);
    auto id = sum_.intern(value);
    pairs_.emplace(key, id);
    return id;
  }

  void emit(const Word &word, bool negative, Monomial &product,
            const Contribution &positive_weight,
            const Contribution &negative_weight) {
    if (word.empty()) {
      sum_.append(product, negative ? negative_weight : positive_weight);
      return;
    }
    const auto descend = [&](const Word &rest, FactorId factor, bool reverse) {
      if (factor == zero)
        return;
      if (factor > minus_one)
        product.push_back(factor);
      emit(rest, negative ^ reverse ^ (factor == minus_one), product,
           positive_weight, negative_weight);
      if (factor > minus_one)
        product.pop_back();
    };
    // Remove adjacent equal factors, or gamma_mu X gamma^mu with X a
    // single vector/gamma. These shorten the word without branching.
    for (std::size_t i = 0; i + 1 < word.size(); ++i) {
      if (word[i] == word[i + 1]) {
        Word rest = word;
        rest.erase(rest.begin() + i, rest.begin() + i + 2);
        descend(rest, pair_factor(word[i], word[i]), false);
        return;
      }
      if (i + 2 < word.size() && is_index(word[i]) && word[i] == word[i + 2]) {
        Word rest = word;
        rest[i] = rest[i + 1];
        rest.erase(rest.begin() + i + 1, rest.begin() + i + 3);
        descend(rest, sum_.intern(2 - dimension_), false);
        return;
      }
    }

    for (std::size_t j = 1; j < word.size(); ++j) {
      Word rest(word.begin() + 1, word.end());
      rest.erase(rest.begin() + j - 1);
      const auto a = word.front(), b = word[j];
      // Consume a dummy index immediately: g(mu,b) gamma_mu -> gamma_b.
      // The identical-index pair is a closed metric loop and contributes D.
      auto replace = [&](std::size_t from, std::size_t to) {
        if (from == to || !is_index(from))
          return false;
        auto it = std::find(rest.begin(), rest.end(), from);
        if (it == rest.end())
          return false;
        *it = to;
        return true;
      };
      const auto coefficient =
          replace(a, b) || replace(b, a) ? one : pair_factor(a, b);
      descend(rest, coefficient, j % 2 == 0);
    }
  }

  std::map<std::pair<std::string, std::string>, int> frame_products_;
  GiNaC::ex dimension_;
  bool single_word_;
  std::vector<GammaFactor> factors_;
  std::map<std::pair<std::size_t, std::size_t>, FactorId> pairs_;
  std::map<std::pair<DiracKind, std::string>, std::size_t> ids_;
  MonomialSum sum_;
};

} // namespace

GiNaC::ex indexed_momentum(const std::string &momentum,
                           const std::string &index) {
  validate_label(momentum, DiracKind::Slash);
  validate_label(index, DiracKind::Index);
  return make_spinor_symbol(SpinorSymbolKind::IndexedMomentum, momentum, index);
}

GiNaC::ex reduce_dirac_trace(const std::vector<GammaFactor> &word,
                             const GiNaC::ex &dimension) {
  Trace trace(dimension);
  trace.accumulate(word, 1);
  return trace.finish();
}

namespace {

void validate_frame(const std::array<std::string, 4> &frame) {
  if (std::set<std::string>(frame.begin(), frame.end()).size() !=
      frame.size()) {
    throw std::invalid_argument("HV frame vectors must be distinct");
  }
  for (const auto &label : frame) {
    if (label.empty() || label.find_first_of(":,") != std::string::npos) {
      throw std::invalid_argument("invalid HV frame momentum label");
    }
  }
}

void accumulate_hv(Trace &trace, const std::vector<GammaFactor> &word,
                   const std::array<std::string, 4> &frame,
                   const GiNaC::ex &weight) {
  // In HV gamma5 squares to one. Remove adjacent pairs before introducing
  // the four physical frame slashes for each remaining insertion.
  std::vector<GammaFactor> compact;
  for (const auto &factor : word) {
    if (factor.kind == DiracKind::Gamma5) {
      if (!factor.label.empty())
        throw std::invalid_argument("gamma5 takes no label");
      if (!compact.empty() && compact.back().kind == DiracKind::Gamma5) {
        compact.pop_back();
        continue;
      }
    }
    compact.push_back(factor);
  }
  std::vector<GammaFactor> expanded;
  GiNaC::ex phase = 1;
  for (const auto &factor : compact) {
    if (factor.kind != DiracKind::Gamma5) {
      expanded.push_back(factor);
      continue;
    }
    phase *= GiNaC::I;
    for (const auto &axis : frame) {
      expanded.push_back({DiracKind::Slash, axis});
    }
  }
  trace.accumulate(expanded, phase * weight);
}

} // namespace

GiNaC::ex reduce_dirac_trace_hv(const std::vector<GammaFactor> &word,
                                const GiNaC::ex &dimension,
                                const std::array<std::string, 4> &frame) {
  validate_frame(frame);
  Trace trace(dimension);
  trace.set_frame(frame);
  accumulate_hv(trace, word, frame, 1);
  return trace.finish();
}

GiNaC::ex
reduce_dirac_sum(std::vector<WeightedTrace> terms, const GiNaC::ex &dimension,
                 const std::optional<std::array<std::string, 4>> &hv_frame) {
  if (hv_frame)
    validate_frame(*hv_frame);
  const auto less_word = [](const std::vector<GammaFactor> &a,
                            const std::vector<GammaFactor> &b) {
    return std::lexicographical_compare(
        a.begin(), a.end(), b.begin(), b.end(),
        [](const GammaFactor &left, const GammaFactor &right) {
          return std::tie(left.kind, left.label) <
                 std::tie(right.kind, right.label);
        });
  };
  std::map<std::vector<GammaFactor>, GiNaC::ex, decltype(less_word)> collected(
      less_word);
  for (auto &term : terms) {
    auto [it, added] =
        collected.try_emplace(std::move(term.word), term.coefficient);
    if (!added)
      it->second += term.coefficient;
  }
  Trace trace(dimension, collected.size() == 1);
  if (hv_frame)
    trace.set_frame(*hv_frame);
  for (const auto &[word, coefficient] : collected) {
    const auto weight = coefficient.expand();
    if (hv_frame)
      accumulate_hv(trace, word, *hv_frame, weight);
    else
      trace.accumulate(word, weight);
  }
  return trace.finish();
}

} // namespace spinach
