#include <spinach/dirac.hpp>
#include <spinach/symbols.hpp>
#include <spinach/tensor.hpp>

#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>
#include <utility>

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

class Trace {
public:
  explicit Trace(const GiNaC::ex &dimension) : dimension_(dimension) {}

  void set_frame(const std::array<std::string, 4> &frame) {
    for (std::size_t i = 0; i < frame.size(); ++i)
      for (std::size_t j = i; j < frame.size(); ++j) {
        auto labels = std::minmax(frame[i], frame[j]);
        frame_products_[labels] = i == j ? (i == 0 ? 1 : -1) : 0;
      }
  }

  GiNaC::ex evaluate(const std::vector<GammaFactor> &input,
                     bool validate_only = false) {
    Word word;
    std::map<std::pair<DiracKind, std::string>, std::size_t> ids;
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
      const auto [it, inserted] = ids.emplace(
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
    if (validate_only || word.size() % 2)
      return 0;
    // Keep a single product along the current pairing path. The first slot
    // carries tr(1) and the sign of the completed permutation.
    GiNaC::exvector product{4}, terms;
    product.reserve(1 + word.size() / 2);
    emit(word, sign, product, terms);
    // A caller-supplied dimension, or a (2-D) contraction, can be a sum.
    return GiNaC::ex(GiNaC::add(std::move(terms))).expand();
  }

private:
  bool is_index(std::size_t id) const {
    return factors_[id].kind == DiracKind::Index;
  }

  GiNaC::ex pair_factor(std::size_t a, std::size_t b) {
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
    pairs_.emplace(key, value);
    return value;
  }

  void emit(const Word &word, int sign, GiNaC::exvector &product,
            GiNaC::exvector &terms) {
    if (word.empty()) {
      product.front() = sign > 0 ? 4 : -4;
      terms.emplace_back(GiNaC::mul(product));
      return;
    }

    const auto descend = [&](const Word &rest, const GiNaC::ex &factor,
                             int branch_sign) {
      if (factor.is_zero())
        return;
      product.push_back(factor);
      emit(rest, branch_sign, product, terms);
      product.pop_back();
    };
    // Remove adjacent equal factors, or gamma_mu X gamma^mu with X a
    // single vector/gamma. These shorten the word without branching.
    for (std::size_t i = 0; i + 1 < word.size(); ++i) {
      if (word[i] == word[i + 1]) {
        Word rest = word;
        rest.erase(rest.begin() + i, rest.begin() + i + 2);
        descend(rest, pair_factor(word[i], word[i]), sign);
        return;
      }
      if (i + 2 < word.size() && is_index(word[i]) && word[i] == word[i + 2]) {
        Word rest = word;
        rest[i] = rest[i + 1];
        rest.erase(rest.begin() + i + 1, rest.begin() + i + 3);
        descend(rest, 2 - dimension_, sign);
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
          replace(a, b) || replace(b, a) ? GiNaC::ex(1) : pair_factor(a, b);
      descend(rest, coefficient, j % 2 ? sign : -sign);
    }
  }

  std::map<std::pair<std::string, std::string>, int> frame_products_;
  GiNaC::ex dimension_;
  std::vector<GammaFactor> factors_;
  std::map<std::pair<std::size_t, std::size_t>, GiNaC::ex> pairs_;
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
  return Trace(dimension).evaluate(word);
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

GiNaC::ex evaluate_hv(const std::vector<GammaFactor> &word,
                      const GiNaC::ex &dimension,
                      const std::array<std::string, 4> &frame,
                      bool validate_only) {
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
  Trace trace(dimension);
  trace.set_frame(frame);
  return (phase * trace.evaluate(expanded, validate_only)).expand();
}

} // namespace

GiNaC::ex reduce_dirac_trace_hv(const std::vector<GammaFactor> &word,
                                const GiNaC::ex &dimension,
                                const std::array<std::string, 4> &frame) {
  validate_frame(frame);
  return evaluate_hv(word, dimension, frame, false);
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
  GiNaC::exvector reduced;
  reduced.reserve(collected.size());
  for (const auto &[word, coefficient] : collected) {
    const auto weight = coefficient.expand();
    const bool cancelled = weight.is_zero();
    const auto trace = hv_frame
                           ? evaluate_hv(word, dimension, *hv_frame, cancelled)
                           : Trace(dimension).evaluate(word, cancelled);
    if (!cancelled)
      reduced.push_back(weight * trace);
  }
  return GiNaC::ex(GiNaC::add(std::move(reduced))).expand();
}

} // namespace spinach
