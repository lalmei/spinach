#include <spinach/dirac.hpp>
#include <spinach/symbols.hpp>
#include <spinach/tensor.hpp>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <limits>
#include <numeric>
#include <map>
#include <set>
#include <stdexcept>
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
struct GammaNode {
  std::size_t id;
  GammaNode *next;
};

// Factor IDs keep the pairing path and the monomial keys independent of
// GiNaC's expression containers. Equal IDs commute inside a monomial.
using FactorId = std::uint32_t;
using Monomial = std::vector<FactorId>;
constexpr FactorId zero = 0, one = 1, minus_one = 2;
// MonomialSum::intern reserves this value by checking the atom count.
constexpr FactorId packed_factor_count = 32;
constexpr FactorId uncached = std::numeric_limits<FactorId>::max();

// Keep multiplicities of the first 32 tensor factors in two-bit lanes.
// Higher IDs and fourth or later occurrences use the sorted overflow vector.
struct ProductKey {
  std::uint64_t counts = 0;
  Monomial overflow;

  bool operator==(const ProductKey &other) const noexcept {
    return counts == other.counts && overflow == other.overflow;
  }

  template <typename Visit> void for_each_power(Visit visit) const {
    auto extra = overflow.begin();
    FactorId id = minus_one + 1;
    for (auto lanes = counts; lanes; lanes >>= 2, ++id) {
      std::size_t power = lanes & 3;
      if (!power)
        continue;
      while (extra != overflow.end() && *extra == id) {
        ++power;
        ++extra;
      }
      visit(id, power);
    }
    while (extra != overflow.end()) {
      const auto begin = extra++;
      while (extra != overflow.end() && *extra == *begin)
        ++extra;
      visit(*begin, static_cast<std::size_t>(extra - begin));
    }
  }
};

struct MonomialHash {
  std::size_t operator()(const ProductKey &key) const noexcept {
    std::size_t hash = std::hash<std::uint64_t>{}(key.counts);
    for (auto id : key.overflow)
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
      if (term.integer && add_small(*small, *term.integer))
        return;
      value_ = GiNaC::ex(*small) + term.exact;
    } else {
      std::get<GiNaC::ex>(value_) += term.exact;
    }
  }

  bool is_zero() const {
    if (const auto *small = std::get_if<long>(&value_))
      return *small == 0;
    return std::get<GiNaC::ex>(value_).is_zero();
  }

  CoefficientSum scaled(const Contribution &scale) const {
    if (const auto *small = std::get_if<long>(&value_)) {
      // Small weights cover the usual signs and binomial coefficients;
      // the larger exact path also handles LONG_MIN times -1.
      constexpr long bound = 32767;
      if (scale.integer && *small >= -bound && *small <= bound &&
          *scale.integer >= -bound && *scale.integer <= bound)
        return CoefficientSum(*small * *scale.integer);
    }
    return CoefficientSum(Contribution(exact() * scale.exact));
  }

  void add(const CoefficientSum &other) {
    auto *small = std::get_if<long>(&value_);
    const auto *increment = std::get_if<long>(&other.value_);
    if (small && increment && add_small(*small, *increment))
      return;
    value_ = exact() + other.exact();
  }

  GiNaC::ex exact() const {
    if (const auto *small = std::get_if<long>(&value_))
      return GiNaC::ex(*small);
    return std::get<GiNaC::ex>(value_);
  }

private:
  static bool add_small(long &value, long increment) {
    if ((increment >= 0 &&
         value > std::numeric_limits<long>::max() - increment) ||
        (increment < 0 && value < std::numeric_limits<long>::min() - increment))
      return false;
    value += increment;
    return true;
  }

  explicit CoefficientSum(long n) : value_(n) {}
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

  // A zero undo token indicates a packed count. Vector offsets are one-based.
  std::size_t insert_factor(ProductKey &path, FactorId factor) const {
    if (unique_width_) {
      path.overflow.push_back(factor);
      return path.overflow.size();
    }
    const auto lane = factor - (minus_one + 1);
    if (lane < packed_factor_count) {
      const auto step = std::uint64_t{1} << (2 * lane);
      const auto mask = 3 * step;
      if ((path.counts & mask) != mask) {
        path.counts += step;
        return 0;
      }
    }
    auto &extra = path.overflow;
    auto at = std::lower_bound(extra.begin(), extra.end(), factor);
    const auto offset = at - extra.begin();
    extra.insert(at, factor);
    return 1 + offset;
  }

  static void remove_factor(ProductKey &path, FactorId factor,
                            std::size_t undo) {
    if (undo == 0)
      path.counts -= std::uint64_t{1} << (2 * (factor - (minus_one + 1)));
    else
      path.overflow.erase(path.overflow.begin() + (undo - 1));
  }

  void append(const ProductKey &path, const Contribution &coefficient) {
    if (unique_width_) {
      unique_factors_.insert(unique_factors_.end(), path.overflow.begin(),
                             path.overflow.end());
      unique_coefficients_.push_back(coefficient.exact);
      return;
    }
    auto [it, added] = terms_.try_emplace(path, coefficient);
    if (!added)
      it->second.add(coefficient);
  }

  GiNaC::ex finish() const {
    GiNaC::epvector terms;
    terms.reserve(terms_.size() + unique_coefficients_.size());
    GiNaC::ex constant = 0;
    const GiNaC::ex unit = 1;
    // GiNaC canonicalizes and copies these pairs into each product.
    GiNaC::epvector factors;
    const auto append_product = [&](const GiNaC::ex &coefficient) {
      auto &product = GiNaC::dynallocate<GiNaC::mul>(factors);
      // Positive powers of plain symbols are already evaluated. Once the
      // constructor has sorted and combined them, mul::eval() returns hold()
      // for two or more factors. A single remaining factor may become a power.
      if (product.nops() >= 2 &&
          std::all_of(factors.begin(), factors.end(),
                      [](const GiNaC::expair &factor) {
                        return GiNaC::is_exactly_a<GiNaC::symbol>(factor.rest);
                      }))
        product.hold();
      terms.emplace_back(product, coefficient);
    };
    if (unique_width_) {
      // Three trailing pairs share the first part across 15 consecutive
      // matchings. Use the binary product constructor to merge two sorted
      // GiNaC products when both parts contain at least two factors.
      if (unique_width_ >= 5 &&
          std::all_of(atoms_.begin() + minus_one + 1, atoms_.end(),
                      [](const GiNaC::ex &atom) {
                        return GiNaC::is_exactly_a<GiNaC::symbol>(atom);
                      })) {
        append_split_products(terms, unit);
        presort_terms_by_hash(terms);
      } else {
        auto id = unique_factors_.begin();
        factors.reserve(unique_width_);
        for (const auto &weight : unique_coefficients_) {
          factors.clear();
          for (std::size_t j = 0; j < unique_width_; ++j)
            factors.emplace_back(atoms_[*id++], unit);
          append_product(weight);
        }
      }
      return GiNaC::dynallocate<GiNaC::add>(std::move(terms), constant);
    }
    if (expand_output_) {
      if (auto expanded = finish_polynomial())
        return *expanded;
    }
    GiNaC::exvector general;
    if (expand_output_)
      general.reserve(terms_.size() + 1);
    for (const auto &[product_key, sum] : terms_) {
      const auto coefficient = sum.exact();
      if (coefficient.is_zero())
        continue;
      if (product_key.counts == 0 && product_key.overflow.empty()) {
        constant += coefficient;
        continue;
      }
      if (expand_output_) {
        // Calling code may supply a composite dimension or scalar weight.
        GiNaC::exvector product;
        product_key.for_each_power([&](FactorId id, std::size_t power) {
          product.insert(product.end(), power, atoms_[id]);
        });
        product.push_back(coefficient);
        general.emplace_back(GiNaC::dynallocate<GiNaC::mul>(product));
      } else {
        factors.clear();
        product_key.for_each_power([&](FactorId id, std::size_t power) {
          factors.emplace_back(atoms_[id],
                               power == 1 ? unit : GiNaC::ex(power));
        });
        append_product(coefficient);
      }
    }
    if (expand_output_) {
      general.push_back(constant);
      return GiNaC::ex(GiNaC::dynallocate<GiNaC::add>(general)).expand();
    }
    return GiNaC::dynallocate<GiNaC::add>(std::move(terms), constant);
  }

private:
  // Present the long sum in ascending hash order. GiNaC's public add
  // constructor still compares the expressions and resolves every hash tie.
  static void presort_terms_by_hash(GiNaC::epvector &terms) {
    if (terms.size() > std::numeric_limits<std::uint32_t>::max())
      return;
    std::vector<std::uint64_t> order;
    order.reserve(terms.size());
    for (std::size_t i = 0; i < terms.size(); ++i)
      order.push_back((std::uint64_t{terms[i].rest.gethash()} << 32) | i);

    // Stable least-significant-byte passes over the high half (the hash).
    std::vector<std::uint64_t> scratch(order.size());
    for (unsigned shift = 32; shift < 64; shift += 8) {
      const auto bucket = [shift](std::uint64_t key) {
        return (key >> shift) & 0xff;
      };
      std::array<std::size_t, 256> ends{};
      for (auto key : order)
        ++ends[bucket(key)];
      std::partial_sum(ends.begin(), ends.end(), ends.begin());
      for (auto it = order.rbegin(); it != order.rend(); ++it)
        scratch[--ends[bucket(*it)]] = *it;
      order.swap(scratch);
    }

    GiNaC::epvector sorted;
    sorted.reserve(terms.size());
    for (auto key : order)
      sorted.push_back(terms[static_cast<std::uint32_t>(key)]);
    terms.swap(sorted);
  }

  void append_split_products(GiNaC::epvector &terms,
                             const GiNaC::ex &unit) const {
    constexpr std::size_t suffix_width = 3;
    using Tail = std::array<FactorId, suffix_width>;
    struct TailHash {
      std::size_t operator()(const Tail &ids) const noexcept {
        std::size_t hash = 0;
        for (auto id : ids)
          hash = hash * 1000003 + id;
        return hash;
      }
    };
    std::unordered_map<Tail, GiNaC::ex, TailHash> suffixes;
    // Every base is a plain symbol and every exponent is a positive integer.
    // A product that collapsed to a single base still needs GiNaC evaluation.
    const auto evaluated = [](GiNaC::mul &product) -> GiNaC::ex {
      if (product.nops() >= 2)
        product.hold();
      return product;
    };
    GiNaC::epvector factors;
    auto partial_product = [&](auto first, auto last) -> GiNaC::ex {
      factors.clear();
      for (; first != last; ++first)
        factors.emplace_back(atoms_[*first], unit);
      return evaluated(GiNaC::dynallocate<GiNaC::mul>(factors));
    };
    const auto prefix_size = unique_width_ - suffix_width;
    GiNaC::ex prefix;
    auto first = unique_factors_.begin();
    for (const auto &weight : unique_coefficients_) {
      const auto split = first + prefix_size;
      if (first == unique_factors_.begin() ||
          !std::equal(first, split, first - unique_width_))
        prefix = partial_product(first, split);
      const Tail tail{split[0], split[1], split[2]};
      // Bound the number of retained GiNaC products on longer traces.
      if (suffixes.size() == 2048)
        suffixes.clear();
      auto [entry, inserted] = suffixes.try_emplace(tail);
      if (inserted)
        entry->second = partial_product(tail.begin(), tail.end());
      auto &product = GiNaC::dynallocate<GiNaC::mul>(prefix, entry->second);
      terms.emplace_back(evaluated(product), weight);
      first += unique_width_;
    }
  }

  void append_sum(const ProductKey &key, const CoefficientSum &sum) {
    auto [it, added] = terms_.try_emplace(key, sum);
    if (!added)
      it->second.add(sum);
  }

  struct Piece {
    Monomial symbols;
    Contribution scale;
  };

  bool read_factor(const GiNaC::ex &factor, Monomial &symbols,
                   GiNaC::ex &coefficient) {
    if (GiNaC::is_a<GiNaC::numeric>(factor)) {
      coefficient *= factor;
      return true;
    }
    GiNaC::ex base = factor;
    unsigned count = 1;
    if (GiNaC::is_a<GiNaC::power>(factor)) {
      base = factor.op(0);
      const auto exponent = factor.op(1);
      // Keep large powers compact in GiNaC instead of unpacking them into IDs.
      if (!GiNaC::is_a<GiNaC::numeric>(exponent))
        return false;
      const auto &number = GiNaC::ex_to<GiNaC::numeric>(exponent);
      if (!number.is_pos_integer() || number > 16)
        return false;
      count = number.to_int();
    }
    if (!GiNaC::is_a<GiNaC::symbol>(base))
      return false;
    symbols.insert(symbols.end(), count, intern(base));
    return true;
  }

  bool read_piece(const GiNaC::ex &term, std::vector<Piece> &pieces) {
    Monomial symbols;
    GiNaC::ex coefficient = 1;
    if (GiNaC::is_a<GiNaC::mul>(term)) {
      for (const auto &factor : term)
        if (!read_factor(factor, symbols, coefficient))
          return false;
    } else if (!read_factor(term, symbols, coefficient)) {
      return false;
    }
    pieces.push_back({std::move(symbols), Contribution(coefficient)});
    return true;
  }

  // Expand each distinct product of composite atoms once. Fold its scalar
  // coefficients and symbol powers into the native sum before building GiNaC
  // products. Arbitrary expressions retain the general GiNaC expansion path.
  std::optional<GiNaC::ex> finish_polynomial() const {
    MonomialSum result;
    // Preserve factor IDs so packed symbol lanes can be transferred together.
    result.atoms_ = atoms_;
    result.ids_ = ids_;
    result.terms_.reserve(terms_.size());
    std::uint64_t symbol_lanes = 0;
    for (FactorId id = minus_one + 1;
         id < atoms_.size() && id - (minus_one + 1) < packed_factor_count; ++id)
      if (GiNaC::is_a<GiNaC::symbol>(atoms_[id]))
        symbol_lanes |= std::uint64_t{3} << (2 * (id - minus_one - 1));

    std::unordered_map<ProductKey, std::vector<Piece>, MonomialHash> expansions;
    for (const auto &[key, sum] : terms_) {
      if (sum.is_zero())
        continue;
      ProductKey symbols, composites;
      symbols.counts = key.counts & symbol_lanes;
      composites.counts = key.counts & ~symbol_lanes;
      for (auto id : key.overflow) {
        auto &part =
            GiNaC::is_a<GiNaC::symbol>(atoms_[id]) ? symbols : composites;
        part.overflow.push_back(id);
      }
      if (!composites.counts && composites.overflow.empty()) {
        result.append_sum(symbols, sum);
        continue;
      }
      auto [cached, inserted] = expansions.try_emplace(composites);
      if (inserted) {
        GiNaC::ex expansion = 1;
        composites.for_each_power([&](FactorId id, std::size_t power) {
          expansion *= GiNaC::pow(atoms_[id], power);
        });
        expansion = expansion.expand();
        if (GiNaC::is_a<GiNaC::add>(expansion)) {
          for (const auto &term : expansion)
            if (!result.read_piece(term, cached->second))
              return std::nullopt;
        } else if (!result.read_piece(expansion, cached->second)) {
          return std::nullopt;
        }
      }
      for (const auto &piece : cached->second) {
        auto product = symbols;
        for (auto id : piece.symbols)
          result.insert_factor(product, id);
        result.append_sum(product, sum.scaled(piece.scale));
      }
    }
    return result.finish();
  }

  std::vector<GiNaC::ex> atoms_{0, 1, -1};
  std::map<GiNaC::ex, FactorId, GiNaC::ex_is_less> ids_;
  std::unordered_map<ProductKey, CoefficientSum, MonomialHash> terms_;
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
    nodes_.clear();
    nodes_.reserve(input.size());

    // Reset only the indices touched by this word, including for sparse IDs.
    for (auto id : word_indices_)
      index_counts_[id] = 0;
    word_indices_.clear();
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
      if (pending_gamma5)
        sign = -sign;
      const auto id = generator_id(factor);
      if (factor.kind == DiracKind::Index) {
        auto &count = index_counts_[id];
        if (count++ == 0)
          word_indices_.push_back(id);
        if (count > 2)
          throw std::invalid_argument("Lorentz index occurs more than twice: " +
                                      factor.label);
      }
      nodes_.push_back({id, nullptr});
    }
    if (pending_gamma5)
      throw std::invalid_argument(
          "unpaired gamma5 requires a different dimensional prescription");
    if (weight.is_zero() || nodes_.size() % 2)
      return;
    // Generator IDs persist across words in a batch. A fixed stride keeps
    // existing slots valid when later words introduce additional generators.
    const auto rows = std::min(factors_.size(), dense_pair_width);
    dense_pairs_.resize(rows * dense_pair_width, uncached);
    product_.counts = 0;
    product_.overflow.clear();
    product_.overflow.reserve(1 + nodes_.size() / 2);
    if (single_word_) {
      emit_word(sign, prepare_weight(weight));
      return;
    }
    // Retain common weights within this trace batch, with bounded storage for
    // callers supplying a different symbolic coefficient for every word.
    auto found = weights_.find(weight);
    if (found == weights_.end()) {
      if (weights_.size() == weight_cache_size)
        weights_.clear();
      found = weights_.emplace(weight, prepare_weight(weight)).first;
    }
    emit_word(sign, found->second);
  }

  GiNaC::ex finish() const { return sum_.finish(); }

private:
  struct PreparedWeight {
    FactorId factor;
    Contribution positive;
    Contribution negative;
  };

  void emit_word(int sign, const PreparedWeight &prepared) {
    if (prepared.factor != one)
      sum_.insert_factor(product_, prepared.factor);
    if (single_word_ && !nodes_.empty() && frame_products_.empty() &&
        prepared.factor == one && nodes_.size() == factors_.size())
      sum_.use_unique_pairings(nodes_.size() / 2);
    for (std::size_t i = 1; i < nodes_.size(); ++i)
      nodes_[i - 1].next = &nodes_[i];
    GammaNode sentinel{0, nodes_.empty() ? nullptr : nodes_.data()};
    emit(sentinel, sign < 0, prepared.positive, prepared.negative);
  }

  PreparedWeight prepare_weight(const GiNaC::ex &weight) {
    GiNaC::ex coefficient = 4, base = weight;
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
    return {sum_.intern(base), Contribution(coefficient),
            Contribution(-coefficient)};
  }

  struct LabelSlot {
    std::uint32_t key = 0;
    std::size_t id = 0;
  };

  std::size_t generator_id(const GammaFactor &factor) {
    // Pack up to two bytes and their length, including embedded zero bytes.
    // The table index may collide; the complete key identifies a hit.
    const auto length = factor.label.size();
    if (length == 1 || length == 2) {
      const auto first = static_cast<unsigned char>(factor.label[0]);
      const unsigned second =
          length == 2 ? static_cast<unsigned char>(factor.label[1]) : 0;
      const auto key =
          static_cast<std::uint32_t>((length << 16) | (second << 8) | first);
      auto &slots =
          factor.kind == DiracKind::Index ? index_slots_ : slash_slots_;
      auto &slot = slots[(first + 17 * second) % slots.size()];
      if (slot.key != key)
        slot = {key, intern_generator(factor)};
      return slot.id;
    }
    return intern_generator(factor);
  }

  std::size_t intern_generator(const GammaFactor &factor) {
    auto &ids = factor.kind == DiracKind::Index ? index_ids_ : slash_ids_;
    auto [it, added] = ids.try_emplace(factor.label, factors_.size());
    if (added) {
      validate_label(factor.label, factor.kind);
      factors_.push_back(factor);
      index_counts_.push_back(0);
    }
    return it->second;
  }

  bool is_index(std::size_t id) const {
    return factors_[id].kind == DiracKind::Index;
  }

  FactorId pair_factor(std::size_t a, std::size_t b) {
    if (a >= dense_pair_width || b >= dense_pair_width)
      return sparse_pair_factor(a, b);
    auto &slot = dense_pairs_[a * dense_pair_width + b];
    if (slot == uncached) {
      slot = make_pair_factor(a, b);
      dense_pairs_[b * dense_pair_width + a] = slot;
    }
    return slot;
  }

  FactorId sparse_pair_factor(std::size_t a, std::size_t b) {
    const auto key = std::minmax(a, b);
    auto [it, added] = sparse_pairs_.try_emplace(key, uncached);
    if (added)
      it->second = make_pair_factor(a, b);
    return it->second;
  }

  FactorId make_pair_factor(std::size_t a, std::size_t b) {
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
    return sum_.intern(value);
  }

  FactorId sandwich_factor() {
    if (sandwich_factor_ == uncached)
      sandwich_factor_ = sum_.intern(2 - dimension_);
    return sandwich_factor_;
  }

  // Nodes remain in one contiguous allocation throughout reduction. A branch
  // unlinks its pair and restores the links and any dummy substitution on
  // return.
  void emit(GammaNode &before, bool negative,
            const Contribution &positive_weight,
            const Contribution &negative_weight) {
    GammaNode *first = before.next;
    if (!first) {
      sum_.append(product_, negative ? negative_weight : positive_weight);
      return;
    }
    const auto descend = [&](GammaNode &head, FactorId factor, bool reverse) {
      if (factor == zero)
        return;
      const auto position =
          factor > minus_one ? sum_.insert_factor(product_, factor) : 0;
      emit(head, negative ^ reverse ^ (factor == minus_one), positive_weight,
           negative_weight);
      if (factor > minus_one)
        sum_.remove_factor(product_, factor, position);
    };

    if (!first->next->next) {
      // The last two generators cannot require a dummy substitution.
      const auto factor = pair_factor(first->id, first->next->id);
      if (factor != zero) {
        const auto &weight = negative != (factor == minus_one)
                                 ? negative_weight
                                 : positive_weight;
        if (factor <= minus_one) {
          sum_.append(product_, weight);
        } else {
          const auto position = sum_.insert_factor(product_, factor);
          sum_.append(product_, weight);
          sum_.remove_factor(product_, factor, position);
        }
      }
      return;
    }

    auto *prev = &before;
    for (; prev->next->next; prev = prev->next) {
      auto *left = prev->next;
      auto *middle = left->next;
      if (left->id == middle->id) {
        prev->next = middle->next;
        descend(before, pair_factor(left->id, left->id), false);
        prev->next = left;
        return;
      }
      auto *right = middle->next;
      if (right && is_index(left->id) && left->id == right->id) {
        // gamma_mu X gamma^mu leaves only X in this part of the chain.
        prev->next = middle;
        middle->next = right->next;
        descend(before, sandwich_factor(), false);
        middle->next = right;
        prev->next = left;
        return;
      }
    }

    // Cyclicity also makes the last and first generators adjacent.
    auto *last = prev->next;
    if (last->id == first->id) {
      prev->next = nullptr;
      descend(*first, pair_factor(first->id, first->id), false);
      prev->next = last;
      return;
    }

    // A dummy sandwich may straddle either side of the trace boundary.
    auto *second = first->next;
    if (last->id == second->id && is_index(last->id)) {
      prev->next = nullptr;
      first->next = second->next;
      descend(before, sandwich_factor(), false);
      first->next = second;
      prev->next = last;
      return;
    }
    if (prev->id == first->id && is_index(first->id)) {
      // Reuse the penultimate node for the surviving last generator.
      prev->id = last->id;
      prev->next = nullptr;
      descend(*first, sandwich_factor(), false);
      prev->id = first->id;
      prev->next = last;
      return;
    }

    bool reverse = false;
    for (auto *prev = first; prev->next; prev = prev->next) {
      auto *partner = prev->next;
      prev->next = partner->next;
      // The first generator serves as sentinel for the shorter chain.
      auto a = first->id, b = partner->id;
      GammaNode *substituted = nullptr;
      if (a != b && (is_index(a) || is_index(b))) {
        for (auto *node = first->next; node; node = node->next) {
          if ((node->id == a && is_index(a)) ||
              (node->id == b && is_index(b))) {
            substituted = node;
            break;
          }
        }
      }
      if (substituted) {
        const auto original = substituted->id;
        substituted->id = original == a ? b : a;
        descend(*first, one, reverse);
        substituted->id = original;
      } else {
        descend(*first, pair_factor(a, b), reverse);
      }
      prev->next = partner;
      reverse = !reverse;
    }
  }

  std::vector<GammaNode> nodes_;
  ProductKey product_;
  std::map<std::pair<std::string, std::string>, int> frame_products_;
  GiNaC::ex dimension_;
  bool single_word_;
  std::vector<GammaFactor> factors_;
  // The first 32 generator IDs use at most 4 KiB for symmetric direct
  // lookup. Beyond that prefix only encountered pairs consume storage.
  static constexpr std::size_t dense_pair_width = 32;
  std::vector<FactorId> dense_pairs_;
  using GeneratorPair = std::pair<std::size_t, std::size_t>;
  struct PairHash {
    std::size_t operator()(const GeneratorPair &pair) const noexcept {
      return pair.first * 1000003 + pair.second;
    }
  };
  std::unordered_map<GeneratorPair, FactorId, PairHash> sparse_pairs_;
  FactorId sandwich_factor_ = uncached;
  std::array<LabelSlot, 64> index_slots_{}, slash_slots_{};
  std::map<std::string, std::size_t> index_ids_, slash_ids_;
  std::vector<unsigned char> index_counts_;
  std::vector<std::size_t> word_indices_;
  static constexpr std::size_t weight_cache_size = 128;
  std::unordered_map<GiNaC::ex, PreparedWeight> weights_;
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
  using Word = std::vector<GammaFactor>;
  const auto hash_word = [](const Word &word) noexcept {
    std::size_t hash = word.size();
    for (const auto &factor : word) {
      const auto value = std::hash<std::string>{}(factor.label) ^
                         static_cast<std::size_t>(factor.kind);
      hash ^= value + 0x9e3779b9u + (hash << 6) + (hash >> 2);
    }
    return hash;
  };
  const auto same_word = [](const Word &left, const Word &right) {
    return std::equal(left.begin(), left.end(), right.begin(), right.end(),
                      [](const GammaFactor &a, const GammaFactor &b) {
                        return a.kind == b.kind && a.label == b.label;
                      });
  };
  std::unordered_map<Word, GiNaC::ex, decltype(hash_word), decltype(same_word)>
      collected(0, hash_word, same_word);
  collected.reserve(terms.size());
  for (auto &term : terms) {
    auto [it, added] =
        collected.try_emplace(std::move(term.word), term.coefficient);
    if (!added)
      it->second += term.coefficient;
  }
  Trace trace(dimension, collected.size() <= 1);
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
