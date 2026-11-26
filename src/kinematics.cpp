#include <spinach/kinematics.hpp>

#include <spinach/massive.hpp>
#include <spinach/simplify.hpp>
#include <spinach/spinor.hpp>
#include <spinach/tensor.hpp>

#include <algorithm>
#include <map>
#include <utility>

namespace spinach {
namespace {

bool same_momentum_dot(const LorentzDot &dot_product, std::string &label) {
  if (dot_product.left.kind != LorentzOperandKind::Momentum ||
      dot_product.right.kind != LorentzOperandKind::Momentum) {
    return false;
  }
  if (dot_product.left.momentum != dot_product.right.momentum) {
    return false;
  }
  label = dot_product.left.momentum;
  return true;
}

GiNaC::ex apply_context_leaf(const GiNaC::ex &expr,
                             const KinematicContext &context) {
  const auto dot_product = parse_dot(expr);
  if (!dot_product) {
    return expr;
  }

  std::string label;
  if (!same_momentum_dot(*dot_product, label)) {
    return expr;
  }

  if (context.is_massless(label)) {
    return 0;
  }
  if (context.is_massive(label)) {
    return GiNaC::pow(mass(label), 2);
  }
  return expr;
}

GiNaC::ex apply_context_assumptions(const GiNaC::ex &expr,
                                    const KinematicContext &context) {
  if (expr.nops() == 0) {
    return apply_context_leaf(expr, context);
  }

  GiNaC::exvector operands;
  operands.reserve(expr.nops());
  bool changed = false;
  for (std::size_t i = 0; i < expr.nops(); ++i) {
    const auto old_operand = expr.op(i);
    const auto new_operand = apply_context_assumptions(old_operand, context);
    changed = changed || !new_operand.is_equal(old_operand);
    operands.push_back(new_operand);
  }

  if (!changed) {
    return apply_context_leaf(expr, context);
  }

  if (GiNaC::is_a<GiNaC::add>(expr)) {
    GiNaC::ex result = 0;
    for (const auto &operand : operands) {
      result += operand;
    }
    return result.expand();
  }

  if (GiNaC::is_a<GiNaC::mul>(expr)) {
    GiNaC::ex result = 1;
    for (const auto &operand : operands) {
      result *= operand;
    }
    return result.expand();
  }

  if (GiNaC::is_a<GiNaC::power>(expr) && operands.size() == 2) {
    return GiNaC::pow(operands[0], operands[1]);
  }

  return expr;
}

GiNaC::ex reduce_conserved_mandelstams(const GiNaC::ex &expr,
                                       const KinematicContext &context) {
  using LabelPair = std::pair<std::string, std::string>;
  std::map<LabelPair, GiNaC::ex> invariants;
  GiNaC::lst equations;
  const auto &massless = context.massless_labels();
  for (const auto &set : context.momentum_conservation_sets()) {
    const std::set<std::string> labels(set.begin(), set.end());
    if (labels.size() < 2 || labels.size() != set.size() || labels.count("") ||
        !std::includes(massless.begin(), massless.end(), labels.begin(),
                       labels.end())) {
      continue;
    }

    // Contract sum_j p_j = 0 with every known massless p_i, including
    // spectators. Each variable has at least one endpoint in the conserved set.
    for (const auto &i : massless) {
      if (i.empty()) {
        continue;
      }
      GiNaC::ex row = 0;
      for (const auto &j : labels) {
        if (i == j) {
          continue; // s_ii = 0
        }
        const auto pair = std::minmax(i, j);
        const auto invariant = sij(pair.first, pair.second);
        invariants.emplace(pair, invariant);
        row += invariant;
      }
      equations.append(row == 0);
    }
  }

  // Solve overlapping declarations together. Lexicographic label-pair
  // ordering selects the same independent invariants in every expression.
  GiNaC::lst variables;
  bool touches_expression = false;
  for (const auto &[pair, variable] : invariants) {
    variables.append(variable);
    touches_expression = touches_expression || expr.has(variable);
  }
  if (!touches_expression) {
    return expr;
  }

  const auto substitutions = GiNaC::lsolve(equations, variables);
  return expr.subs(substitutions, GiNaC::subs_options::no_pattern);
}

} // namespace

KinematicContext &KinematicContext::assume_massless(const std::string &label) {
  massive_.erase(label);
  massless_.insert(label);
  return *this;
}

KinematicContext &KinematicContext::assume_massive(const std::string &label) {
  massless_.erase(label);
  massive_.insert(label);
  return *this;
}

KinematicContext &KinematicContext::assume_momentum_conservation(
    const std::vector<std::string> &labels) {
  momentum_conservation_sets_.push_back(labels);
  return *this;
}

bool KinematicContext::is_massless(const std::string &label) const {
  return massless_.find(label) != massless_.end();
}

bool KinematicContext::is_massive(const std::string &label) const {
  return massive_.find(label) != massive_.end();
}

const std::set<std::string> &KinematicContext::massless_labels() const {
  return massless_;
}

const std::set<std::string> &KinematicContext::massive_labels() const {
  return massive_;
}

const std::vector<std::vector<std::string>> &
KinematicContext::momentum_conservation_sets() const {
  return momentum_conservation_sets_;
}

GiNaC::ex simplify_spinor(const GiNaC::ex &expr,
                          const KinematicContext &context) {
  const auto baseline = simplify_spinor(expr);
  const auto contextual = apply_context_assumptions(baseline, context);
  return simplify_spinor(reduce_conserved_mandelstams(contextual, context));
}

} // namespace spinach
