#include <spinach/simplify.hpp>

#include <spinach/chain.hpp>
#include <spinach/massive.hpp>
#include <spinach/spinor.hpp>
#include <spinach/symbols.hpp>
#include <spinach/tensor.hpp>

#include <algorithm>
#include <array>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace spinach {
namespace {

GiNaC::ex bracket_symbol(SpinorSymbolKind kind, const std::string &first,
                         const std::string &second) {
  switch (kind) {
  case SpinorSymbolKind::Angle:
    return spa(first, second);
  case SpinorSymbolKind::Square:
    return spb(first, second);
  default:
    return 0;
  }
}

GiNaC::ex schouten_monomial(SpinorSymbolKind kind,
                            const std::array<std::string, 4> &labels,
                            int pairing) {
  switch (pairing) {
  case 0:
    return bracket_symbol(kind, labels[0], labels[1]) *
           bracket_symbol(kind, labels[2], labels[3]);
  case 1:
    return bracket_symbol(kind, labels[0], labels[2]) *
           bracket_symbol(kind, labels[3], labels[1]);
  case 2:
    return bracket_symbol(kind, labels[0], labels[3]) *
           bracket_symbol(kind, labels[1], labels[2]);
  default:
    return 0;
  }
}

std::optional<std::array<std::string, 4>>
sorted_four_labels(const SpinorSymbol &left, const SpinorSymbol &right) {
  std::set<std::string> labels{left.first, left.second, right.first,
                               right.second};
  if (labels.size() != 4) {
    return std::nullopt;
  }

  std::array<std::string, 4> sorted{};
  std::copy(labels.begin(), labels.end(), sorted.begin());
  return sorted;
}

GiNaC::ex simplify_leaf(const GiNaC::ex &expr);
GiNaC::ex simplify_little_group_epsilon(const GiNaC::ex &expr);

std::string massive_label_key(const MassiveSpinorLabel &label) {
  return label.momentum + ":" + label.little_group;
}

bool same_massive_momentum(const MassiveSpinorLabel &left,
                           const MassiveSpinorLabel &right) {
  return left.momentum == right.momentum;
}

GiNaC::ex make_massive_bracket(const MassiveSpinorBracket &bracket) {
  if (bracket.kind == MassiveBracketKind::Angle) {
    return mspa(bracket.left.momentum, bracket.left.little_group,
                bracket.right.momentum, bracket.right.little_group);
  }
  return mspb(bracket.left.momentum, bracket.left.little_group,
              bracket.right.momentum, bracket.right.little_group);
}

GiNaC::ex
massive_same_momentum_contraction(const MassiveSpinorBracket &bracket) {
  const auto epsilon = simplify_little_group_epsilon(
      lg_eps(bracket.left.little_group, bracket.right.little_group));
  if (epsilon.is_zero()) {
    return 0;
  }

  const auto momentum_mass = mass(bracket.left.momentum);
  if (bracket.kind == MassiveBracketKind::Angle) {
    return -momentum_mass * epsilon;
  }
  return momentum_mass * epsilon;
}

GiNaC::ex simplify_massive_bracket(const GiNaC::ex &expr) {
  const auto parsed = parse_massive_spinor_bracket(expr);
  if (!parsed) {
    return expr;
  }

  if (same_massive_momentum(parsed->left, parsed->right)) {
    return massive_same_momentum_contraction(*parsed);
  }

  if (massive_label_key(parsed->right) < massive_label_key(parsed->left)) {
    MassiveSpinorBracket reversed{parsed->kind, parsed->right, parsed->left};
    return -make_massive_bracket(reversed);
  }

  return expr;
}

GiNaC::ex simplify_little_group_epsilon(const GiNaC::ex &expr) {
  const auto parsed = parse_lg_eps(expr);
  if (!parsed) {
    return expr;
  }

  if (parsed->first == parsed->second) {
    return 0;
  }
  if (parsed->second < parsed->first) {
    return -lg_eps(parsed->second, parsed->first);
  }
  return expr;
}

GiNaC::ex simplify_massive_vector(const GiNaC::ex &expr) {
  const auto parsed = parse_massive_vector(expr);
  if (!parsed) {
    return expr;
  }

  if (parsed->second_little_group < parsed->first_little_group) {
    return epsv(parsed->momentum, parsed->second_little_group,
                parsed->first_little_group, parsed->lorentz_index);
  }
  return expr;
}

std::string lorentz_operand_key(const LorentzOperand &operand) {
  switch (operand.kind) {
  case LorentzOperandKind::Momentum:
    return "0:" + operand.momentum;
  case LorentzOperandKind::MassiveVector:
    return "1:" + operand.momentum + ":" + operand.lorentz_index + ":" +
           operand.first_little_group + ":" + operand.second_little_group;
  }
  return "";
}

LorentzOperand canonicalize_lorentz_operand(LorentzOperand operand) {
  if (operand.kind == LorentzOperandKind::MassiveVector &&
      operand.second_little_group < operand.first_little_group) {
    std::swap(operand.first_little_group, operand.second_little_group);
  }
  return operand;
}

bool is_matching_momentum_vector_pair(const LorentzOperand &left,
                                      const LorentzOperand &right) {
  return left.kind == LorentzOperandKind::Momentum &&
         right.kind == LorentzOperandKind::MassiveVector &&
         left.momentum == right.momentum;
}

GiNaC::ex simplify_lorentz_dot(const GiNaC::ex &expr) {
  const auto parsed = parse_dot(expr);
  if (!parsed) {
    return expr;
  }

  auto left = canonicalize_lorentz_operand(parsed->left);
  auto right = canonicalize_lorentz_operand(parsed->right);

  if (is_matching_momentum_vector_pair(left, right) ||
      is_matching_momentum_vector_pair(right, left)) {
    return 0;
  }

  if (lorentz_operand_key(right) < lorentz_operand_key(left)) {
    std::swap(left, right);
  }

  const auto normalized = dot(left, right);
  if (!normalized.is_equal(expr)) {
    return normalized;
  }
  return expr;
}

GiNaC::ex simplify_metric(const GiNaC::ex &expr) {
  const auto parsed = parse_metric(expr);
  if (!parsed) {
    return expr;
  }

  if (parsed->second < parsed->first) {
    return metric(parsed->second, parsed->first);
  }
  return expr;
}

std::optional<GiNaC::ex>
make_indexed_lorentz_operand(const LorentzOperand &operand) {
  switch (operand.kind) {
  case LorentzOperandKind::MassiveVector:
    return GiNaC::ex(epsv(operand.momentum, operand.first_little_group,
                          operand.second_little_group, operand.lorentz_index));
  case LorentzOperandKind::Momentum:
    break;
  }
  return std::nullopt;
}

std::optional<std::string>
metric_replacement_index(const MetricTensor &metric_tensor,
                         const LorentzOperand &operand) {
  if (operand.kind != LorentzOperandKind::MassiveVector ||
      metric_tensor.first == metric_tensor.second) {
    return std::nullopt;
  }

  if (operand.lorentz_index == metric_tensor.first) {
    return metric_tensor.second;
  }
  if (operand.lorentz_index == metric_tensor.second) {
    return metric_tensor.first;
  }
  return std::nullopt;
}

// A metric and its vector must both be top-level factors. One occurrence in
// any other subtree already rules out the rewrite, irrespective of the power
// or the number of summands carrying that index.
bool count_lorentz_indices(const GiNaC::ex &factor,
                           std::map<std::string, int> &counts) {
  if (GiNaC::is_a<GiNaC::indexed>(factor)) {
    // Native GiNaC index spaces have no mapping to Spinach's Lorentz labels.
    return false;
  }
  for (std::size_t i = 0; i < factor.nops(); ++i) {
    if (!count_lorentz_indices(factor.op(i), counts)) {
      return false;
    }
  }
  const auto symbol = parse_spinor_symbol(factor);
  if (symbol && symbol->kind == SpinorSymbolKind::IndexedMomentum) {
    ++counts[symbol->second];
  } else if (const auto tensor = parse_metric(factor)) {
    ++counts[tensor->first];
    ++counts[tensor->second];
  } else if (const auto vector = parse_massive_vector(factor)) {
    ++counts[vector->lorentz_index];
  } else if (const auto chain = parse_spinor_chain(factor)) {
    for (const auto &segment : chain->segments) {
      if (segment.kind == ChainSegmentKind::Gamma) {
        ++counts[segment.label];
      }
    }
  }
  // A Lorentz dot product is scalar. Its operand indices are bound inside it.
  return true;
}

GiNaC::ex product_from_factors(const GiNaC::exvector &factors) {
  GiNaC::ex result = 1;
  for (const auto &factor : factors) {
    result *= factor;
  }
  return result;
}

std::optional<GiNaC::ex>
contract_metric_vector_product(const GiNaC::exvector &input_factors) {
  if (std::none_of(input_factors.begin(), input_factors.end(),
                   [](const GiNaC::ex &factor) {
                     return parse_metric(factor).has_value();
                   })) {
    return std::nullopt;
  }
  GiNaC::exvector factors = input_factors;
  bool changed = false;
  bool progress = true;

  while (progress) {
    progress = false;
    std::map<std::string, int> counts;
    for (const auto &factor : factors) {
      if (!count_lorentz_indices(factor, counts)) {
        return std::nullopt;
      }
    }

    for (std::size_t metric_idx = 0; metric_idx < factors.size(); ++metric_idx) {
      const auto metric_tensor = parse_metric(factors[metric_idx]);
      if (!metric_tensor || metric_tensor->first == metric_tensor->second) {
        continue;
      }

      for (std::size_t vector_idx = 0; vector_idx < factors.size();
           ++vector_idx) {
        if (vector_idx == metric_idx) {
          continue;
        }

        auto operand = parse_lorentz_operand(factors[vector_idx]);
        if (!operand) {
          continue;
        }

        const auto replacement =
            metric_replacement_index(*metric_tensor, *operand);
        if (!replacement) {
          continue;
        }

        const auto matched_count = counts.find(operand->lorentz_index);
        const auto replacement_count = counts.find(*replacement);
        if (matched_count == counts.end() || replacement_count == counts.end() ||
            matched_count->second != 2 || replacement_count->second != 1) {
          continue;
        }

        operand->lorentz_index = *replacement;
        *operand = canonicalize_lorentz_operand(*operand);
        const auto rewritten = make_indexed_lorentz_operand(*operand);
        if (!rewritten) {
          continue;
        }
        factors[metric_idx] = 1;
        factors[vector_idx] = *rewritten;
        changed = true;
        progress = true;
        break;
      }

      if (progress) {
        break;
      }
    }
  }

  if (!changed) {
    return std::nullopt;
  }
  return product_from_factors(factors);
}

struct BracketPower {
  SpinorSymbol bracket;
  GiNaC::ex base;
  GiNaC::numeric exponent;
};

std::optional<BracketPower> integral_bracket_power(const GiNaC::ex &factor) {
  GiNaC::ex base = factor;
  GiNaC::numeric exponent = 1;
  if (GiNaC::is_a<GiNaC::power>(factor)) {
    const auto power = factor.op(1);
    if (!GiNaC::is_a<GiNaC::numeric>(power) ||
        !GiNaC::ex_to<GiNaC::numeric>(power).is_integer()) {
      return std::nullopt;
    }
    exponent = GiNaC::ex_to<GiNaC::numeric>(power);
    base = factor.op(0);
  }
  const auto bracket = parse_spinor_symbol(base);
  if (!bracket || (bracket->kind != SpinorSymbolKind::Angle &&
                   bracket->kind != SpinorSymbolKind::Square)) {
    return std::nullopt;
  }
  return BracketPower{*bracket, base, exponent};
}

GiNaC::ex convert_bracket_product_to_mandelstam(const GiNaC::ex &expr) {
  if (!GiNaC::is_a<GiNaC::mul>(expr)) {
    return expr;
  }

  GiNaC::ex product = 1;
  std::vector<BracketPower> angles, squares;
  for (std::size_t i = 0; i < expr.nops(); ++i) {
    const auto factor = expr.op(i);
    const auto power = integral_bracket_power(factor);
    if (!power) {
      product *= factor;
      continue;
    }
    auto &powers =
        power->bracket.kind == SpinorSymbolKind::Angle ? angles : squares;
    powers.push_back(*power);
  }

  for (auto &angle : angles) {
    for (auto &square : squares) {
      if (angle.bracket.first != square.bracket.second ||
          angle.bracket.second != square.bracket.first) {
        continue;
      }
      // Pair only on the same side of the fraction. Keep any excess power
      // on its original bracket, even for arbitrarily large GiNaC integers.
      GiNaC::numeric pairs;
      if (angle.exponent.is_positive() && square.exponent.is_positive()) {
        pairs = std::min(angle.exponent, square.exponent);
      } else if (angle.exponent.is_negative() &&
                 square.exponent.is_negative()) {
        pairs = std::max(angle.exponent, square.exponent);
      } else {
        continue;
      }
      const auto invariant =
          simplify_leaf(sij(angle.bracket.first, angle.bracket.second));
      product *= GiNaC::pow(invariant, pairs);
      angle.exponent -= pairs;
      square.exponent -= pairs;
    }
    product *= GiNaC::pow(angle.base, angle.exponent);
  }
  for (const auto &square : squares) {
    product *= GiNaC::pow(square.base, square.exponent);
  }
  return product;
}

GiNaC::ex rebuild_to_mandelstam(const GiNaC::ex &expr) {
  if (expr.nops() == 0) {
    return convert_bracket_product_to_mandelstam(expr);
  }

  GiNaC::exvector converted;
  converted.reserve(expr.nops());
  bool changed = false;

  for (std::size_t i = 0; i < expr.nops(); ++i) {
    const auto old_op = expr.op(i);
    const auto new_op = rebuild_to_mandelstam(old_op);
    changed = changed || !new_op.is_equal(old_op);
    converted.push_back(new_op);
  }

  if (!changed) {
    return convert_bracket_product_to_mandelstam(expr);
  }

  if (GiNaC::is_a<GiNaC::add>(expr)) {
    GiNaC::ex result = 0;
    for (const auto &term : converted) {
      result += term;
    }
    return result;
  }

  if (GiNaC::is_a<GiNaC::mul>(expr)) {
    GiNaC::ex result = 1;
    for (const auto &factor : converted) {
      result *= factor;
    }
    return convert_bracket_product_to_mandelstam(result);
  }

  if (GiNaC::is_a<GiNaC::power>(expr) && converted.size() == 2) {
    return GiNaC::pow(converted[0], converted[1]);
  }

  return expr;
}

GiNaC::ex canonicalize_bracket_product(const GiNaC::ex &expr) {
  if (GiNaC::is_a<GiNaC::mul>(expr)) {
    GiNaC::ex result = 1;
    for (std::size_t i = 0; i < expr.nops(); ++i) {
      result *= simplify_leaf(expr.op(i));
    }
    return result.expand();
  }
  return simplify_leaf(expr);
}

std::optional<std::pair<int, GiNaC::numeric>>
classify_schouten_term(const GiNaC::ex &term, SpinorSymbolKind kind,
                       const std::array<std::string, 4> &labels) {
  const auto normalized_term = canonicalize_bracket_product(term);
  for (int pairing = 0; pairing < 3; ++pairing) {
    const auto monomial =
        canonicalize_bracket_product(schouten_monomial(kind, labels, pairing));
    const auto ratio = (normalized_term / monomial).normal();
    if (GiNaC::is_a<GiNaC::numeric>(ratio) && !ratio.is_zero()) {
      return std::pair{pairing, GiNaC::ex_to<GiNaC::numeric>(ratio)};
    }
  }
  return std::nullopt;
}

bool extract_bilinear_brackets(const GiNaC::ex &term, SpinorSymbolKind kind,
                               GiNaC::ex &coefficient, SpinorSymbol &left,
                               SpinorSymbol &right) {
  coefficient = 1;
  std::vector<SpinorSymbol> brackets;

  const auto visit_factor = [&](const GiNaC::ex &factor) {
    if (const auto parsed = parse_spinor_symbol(factor)) {
      if (parsed->kind != kind) {
        return false;
      }
      brackets.push_back(*parsed);
      return true;
    }

    coefficient *= factor;
    return true;
  };

  if (GiNaC::is_a<GiNaC::mul>(term)) {
    for (std::size_t i = 0; i < term.nops(); ++i) {
      if (!visit_factor(term.op(i))) {
        return false;
      }
    }
  } else if (const auto parsed = parse_spinor_symbol(term)) {
    if (parsed->kind != kind) {
      return false;
    }
    brackets.push_back(*parsed);
  } else {
    return false;
  }

  if (brackets.size() != 2 || !coefficient.info(GiNaC::info_flags::numeric)) {
    return false;
  }

  left = brackets[0];
  right = brackets[1];
  return true;
}

GiNaC::ex apply_schouten_identities(const GiNaC::ex &expr) {
  if (!GiNaC::is_a<GiNaC::add>(expr)) {
    return expr;
  }

  const auto reduce_kind = [&](SpinorSymbolKind kind, const GiNaC::ex &input) {
    if (!GiNaC::is_a<GiNaC::add>(input)) {
      return input;
    }

    std::map<std::array<std::string, 4>, std::array<GiNaC::ex, 3>> groups;
    GiNaC::ex remainder = 0;

    for (std::size_t i = 0; i < input.nops(); ++i) {
      const auto term = input.op(i);
      GiNaC::ex coefficient;
      SpinorSymbol left;
      SpinorSymbol right;
      if (!extract_bilinear_brackets(term, kind, coefficient, left, right)) {
        remainder += term;
        continue;
      }

      const auto labels = sorted_four_labels(left, right);
      if (!labels) {
        remainder += term;
        continue;
      }

      const auto classified = classify_schouten_term(term, kind, *labels);
      if (!classified) {
        remainder += term;
        continue;
      }

      groups[*labels][classified->first] += classified->second;
    }

    GiNaC::ex result = remainder;
    for (const auto &[labels, coefficients] : groups) {
      const auto &c0 = coefficients[0];
      const auto &c1 = coefficients[1];
      const auto &c2 = coefficients[2];
      if (c0.is_zero() && c1.is_zero() && c2.is_zero()) {
        continue;
      }

      result += (c0 - c2) * canonicalize_bracket_product(
                                schouten_monomial(kind, labels, 0));
      result += (c1 - c2) * canonicalize_bracket_product(
                                schouten_monomial(kind, labels, 1));
    }

    return result.expand();
  };

  const auto after_angle = reduce_kind(SpinorSymbolKind::Angle, expr);
  return reduce_kind(SpinorSymbolKind::Square, after_angle);
}

GiNaC::ex simplify_leaf(const GiNaC::ex &expr) {
  const auto parsed = parse_spinor_symbol(expr);
  if (!parsed) {
    return expr;
  }

  const auto &symbol = *parsed;
  switch (symbol.kind) {
  case SpinorSymbolKind::Chain: {
    const auto normalized = canonicalize_spinor_chain(expr);
    if (!normalized.is_equal(expr)) {
      return normalized;
    }
    return expr;
  }
  case SpinorSymbolKind::MassiveAngle:
  case SpinorSymbolKind::MassiveSquare:
    return simplify_massive_bracket(expr);
  case SpinorSymbolKind::Mass:
  case SpinorSymbolKind::IndexedMomentum:
    return expr;
  case SpinorSymbolKind::LittleGroupEpsilon:
    return simplify_little_group_epsilon(expr);
  case SpinorSymbolKind::MassiveVector:
    return simplify_massive_vector(expr);
  case SpinorSymbolKind::LorentzDot:
    return simplify_lorentz_dot(expr);
  case SpinorSymbolKind::Metric:
    return simplify_metric(expr);
  case SpinorSymbolKind::Angle:
  case SpinorSymbolKind::Square:
  case SpinorSymbolKind::Mandelstam:
    break;
  }

  if (symbol.first == symbol.second) {
    return 0;
  }

  if (symbol.first < symbol.second) {
    return expr;
  }

  if (symbol.kind == SpinorSymbolKind::Mandelstam) {
    return sij(symbol.second, symbol.first);
  }

  // Angle and square brackets are antisymmetric. This canonicalization is
  // intentionally label-based until a richer particle/momentum model exists.
  return -make_spinor_symbol(symbol.kind, symbol.second, symbol.first);
}

GiNaC::ex rebuild_container(const GiNaC::ex &expr) {
  GiNaC::exvector simplified;
  simplified.reserve(expr.nops());
  bool changed = false;

  for (std::size_t i = 0; i < expr.nops(); ++i) {
    const auto old_op = expr.op(i);
    const auto new_op = simplify_spinor(old_op);
    changed = changed || !new_op.is_equal(old_op);
    simplified.push_back(new_op);
  }

  if (GiNaC::is_a<GiNaC::mul>(expr)) {
    if (const auto contracted = contract_metric_vector_product(simplified)) {
      return contracted->expand();
    }

    if (!changed) {
      return simplify_leaf(expr);
    }

    return product_from_factors(simplified).expand();
  }

  if (!changed && GiNaC::is_a<GiNaC::add>(expr)) {
    return apply_schouten_identities(expr);
  }

  if (!changed) {
    return simplify_leaf(expr);
  }

  if (GiNaC::is_a<GiNaC::add>(expr)) {
    GiNaC::ex result = 0;
    for (const auto &term : simplified) {
      result += term;
    }
    return apply_schouten_identities(result.expand());
  }

  if (GiNaC::is_a<GiNaC::power>(expr) && simplified.size() == 2) {
    return GiNaC::pow(simplified[0], simplified[1]);
  }

  return expr;
}

} // namespace

GiNaC::ex simplify_spinor(const GiNaC::ex &expr) {
  if (expr.nops() == 0) {
    return simplify_leaf(expr);
  }
  return rebuild_container(expr);
}

GiNaC::ex to_mandelstam(const GiNaC::ex &expr) {
  return rebuild_to_mandelstam(expr);
}

} // namespace spinach
