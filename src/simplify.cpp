#include <spinach/simplify.hpp>

#include <spinach/chain.hpp>
#include <spinach/spinor.hpp>
#include <spinach/symbols.hpp>

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <sstream>
#include <utility>
#include <vector>

namespace spinach {
namespace {

using LabelPair = std::pair<std::string, std::string>;

LabelPair ordered_pair(std::string first, std::string second) {
  if (second < first) {
    std::swap(first, second);
  }
  return {std::move(first), std::move(second)};
}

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

GiNaC::ex convert_bracket_product_to_mandelstam(const GiNaC::ex &expr) {
  if (!GiNaC::is_a<GiNaC::mul>(expr)) {
    return expr;
  }

  GiNaC::ex coefficient = 1;
  std::optional<SpinorSymbol> angle;
  std::optional<SpinorSymbol> square;

  const auto visit_factor = [&](const GiNaC::ex &factor) {
    if (const auto parsed = parse_spinor_symbol(factor)) {
      if (parsed->kind == SpinorSymbolKind::Angle) {
        if (angle) {
          return false;
        }
        angle = *parsed;
        return true;
      }
      if (parsed->kind == SpinorSymbolKind::Square) {
        if (square) {
          return false;
        }
        square = *parsed;
        return true;
      }
      return false;
    }

    coefficient *= factor;
    return coefficient.info(GiNaC::info_flags::numeric);
  };

  for (std::size_t i = 0; i < expr.nops(); ++i) {
    if (!visit_factor(expr.op(i))) {
      return expr;
    }
  }

  if (!angle || !square) {
    return expr;
  }

  if (angle->first == square->second && angle->second == square->first) {
    return coefficient *
           simplify_leaf(sij(angle->first, angle->second));
  }

  return expr;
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
    return result.expand();
  }

  if (GiNaC::is_a<GiNaC::mul>(expr)) {
    GiNaC::ex result = 1;
    for (const auto &factor : converted) {
      result *= factor;
    }
    return convert_bracket_product_to_mandelstam(result.expand());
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

      result += (c0 - c2) *
                 canonicalize_bracket_product(
                     schouten_monomial(kind, labels, 0));
      result += (c1 - c2) *
                 canonicalize_bracket_product(
                     schouten_monomial(kind, labels, 1));
    }

    return result.expand();
  };

  const auto after_angle = reduce_kind(SpinorSymbolKind::Angle, expr);
  return reduce_kind(SpinorSymbolKind::Square, after_angle);
}

GiNaC::ex apply_momentum_conservation(const GiNaC::ex &expr);

GiNaC::ex finalize_sum(const GiNaC::ex &expr) {
  return apply_momentum_conservation(apply_schouten_identities(expr));
}

GiNaC::ex simplify_leaf(const GiNaC::ex &expr) {
  const auto parsed = parse_spinor_symbol(expr);
  if (!parsed) {
    return expr;
  }

  const auto &symbol = *parsed;
  if (symbol.kind == SpinorSymbolKind::Chain) {
    const auto normalized = canonicalize_spinor_chain(expr);
    if (!normalized.is_equal(expr)) {
      return normalized;
    }
    return expr;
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

void collect_spinor_labels(const GiNaC::ex &expr,
                           std::set<std::string> &labels) {
  if (const auto chain = parse_spinor_chain(expr)) {
    if (!chain->left.empty()) {
      labels.insert(chain->left);
    }
    if (!chain->right.empty()) {
      labels.insert(chain->right);
    }
    for (const auto &segment : chain->segments) {
      if (!segment.label.empty()) {
        labels.insert(segment.label);
      }
    }
    return;
  }

  if (const auto parsed = parse_spinor_symbol(expr)) {
    if (!parsed->first.empty()) {
      labels.insert(parsed->first);
    }
    if (!parsed->second.empty()) {
      labels.insert(parsed->second);
    }
  }

  for (std::size_t i = 0; i < expr.nops(); ++i) {
    collect_spinor_labels(expr.op(i), labels);
  }
}

bool extract_linear_mandelstam_term(
    const GiNaC::ex &term, const std::map<LabelPair, std::size_t> &index,
    GiNaC::ex &coefficient, std::size_t &variable) {
  coefficient = 1;
  bool found = false;

  const auto visit_factor = [&](const GiNaC::ex &factor) {
    if (const auto parsed = parse_spinor_symbol(factor);
        parsed && parsed->kind == SpinorSymbolKind::Mandelstam) {
      if (found) {
        return false;
      }
      const auto it = index.find(ordered_pair(parsed->first, parsed->second));
      if (it == index.end()) {
        return false;
      }
      variable = it->second;
      found = true;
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
  } else if (!visit_factor(term)) {
    return false;
  }

  return found && coefficient.info(GiNaC::info_flags::numeric);
}

std::vector<std::vector<GiNaC::ex>>
momentum_rows(const std::vector<std::string> &labels,
              const std::vector<LabelPair> &variables) {
  std::vector<std::vector<GiNaC::ex>> rows(
      labels.size(), std::vector<GiNaC::ex>(variables.size(), 0));

  for (std::size_t row = 0; row < labels.size(); ++row) {
    for (std::size_t col = 0; col < variables.size(); ++col) {
      if (variables[col].first == labels[row] ||
          variables[col].second == labels[row]) {
        rows[row][col] = 1;
      }
    }
  }

  std::size_t rank = 0;
  for (std::size_t lead = 0; lead < variables.size() && rank < rows.size();
       ++lead) {
    auto pivot = rank;
    while (pivot < rows.size() && rows[pivot][lead].is_zero()) {
      ++pivot;
    }
    if (pivot == rows.size()) {
      continue;
    }

    if (pivot != rank) {
      std::swap(rows[pivot], rows[rank]);
    }

    const auto pivot_value = rows[rank][lead];
    for (auto &entry : rows[rank]) {
      entry = (entry / pivot_value).normal();
    }

    for (std::size_t row = 0; row < rows.size(); ++row) {
      if (row == rank || rows[row][lead].is_zero()) {
        continue;
      }
      const auto scale = rows[row][lead];
      for (std::size_t col = lead; col < variables.size(); ++col) {
        rows[row][col] = (rows[row][col] - scale * rows[rank][col]).normal();
      }
    }

    ++rank;
  }

  rows.resize(rank);
  return rows;
}

GiNaC::ex apply_momentum_conservation(const GiNaC::ex &expr) {
  std::set<std::string> label_set;
  collect_spinor_labels(expr, label_set);
  if (label_set.size() < 3) {
    return expr;
  }

  const std::vector<std::string> labels(label_set.begin(), label_set.end());
  std::vector<LabelPair> variables;
  variables.reserve(labels.size() * (labels.size() - 1) / 2);
  for (std::size_t i = 0; i < labels.size(); ++i) {
    for (std::size_t j = i + 1; j < labels.size(); ++j) {
      variables.emplace_back(labels[i], labels[j]);
    }
  }

  std::map<LabelPair, std::size_t> index;
  for (std::size_t i = 0; i < variables.size(); ++i) {
    index.emplace(variables[i], i);
  }

  std::vector<GiNaC::ex> coefficients(variables.size(), 0);
  GiNaC::ex remainder = 0;
  const auto add_term = [&](const GiNaC::ex &term) {
    GiNaC::ex coefficient;
    std::size_t variable = 0;
    if (extract_linear_mandelstam_term(term, index, coefficient, variable)) {
      coefficients[variable] += coefficient;
    } else {
      remainder += term;
    }
  };

  if (GiNaC::is_a<GiNaC::add>(expr)) {
    for (std::size_t i = 0; i < expr.nops(); ++i) {
      add_term(expr.op(i));
    }
  } else {
    add_term(expr);
  }

  for (const auto &row : momentum_rows(labels, variables)) {
    auto pivot = row.size();
    for (std::size_t col = 0; col < row.size(); ++col) {
      if (!row[col].is_zero()) {
        pivot = col;
        break;
      }
    }
    if (pivot == row.size() || coefficients[pivot].is_zero()) {
      continue;
    }

    const auto scale = coefficients[pivot];
    for (std::size_t col = pivot; col < coefficients.size(); ++col) {
      coefficients[col] = (coefficients[col] - scale * row[col]).normal();
    }
  }

  GiNaC::ex result = remainder;
  for (std::size_t i = 0; i < variables.size(); ++i) {
    if (!coefficients[i].is_zero()) {
      result += coefficients[i] * sij(variables[i].first, variables[i].second);
    }
  }
  return result.expand();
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

  if (!changed && GiNaC::is_a<GiNaC::add>(expr)) {
    return finalize_sum(expr);
  }

  if (!changed) {
    return simplify_leaf(expr);
  }

  if (GiNaC::is_a<GiNaC::add>(expr)) {
    GiNaC::ex result = 0;
    for (const auto &term : simplified) {
      result += term;
    }
    return finalize_sum(result.expand());
  }

  if (GiNaC::is_a<GiNaC::mul>(expr)) {
    GiNaC::ex result = 1;
    for (const auto &factor : simplified) {
      result *= factor;
    }
    return result.expand();
  }

  if (GiNaC::is_a<GiNaC::power>(expr) && simplified.size() == 2) {
    return GiNaC::pow(simplified[0], simplified[1]);
  }

  return expr;
}

} // namespace

GiNaC::ex simplify_spinor(const GiNaC::ex &expr) {
  // Future layers: massive spinors, dimensional-regularization models, and
  // richer spinor-chain gamma-matrix structure.
  if (expr.nops() == 0) {
    return simplify_leaf(expr);
  }
  return rebuild_container(expr);
}

GiNaC::ex to_mandelstam(const GiNaC::ex &expr) {
  return rebuild_to_mandelstam(expr);
}

} // namespace spinach
