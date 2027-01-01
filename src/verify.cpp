#include "rewrite.hpp"
#include <spinach/expression.hpp>
#include <spinach/spinor.hpp>

#include <algorithm>

namespace spinach {
namespace {
using namespace GiNaC;

bool contains(const ex &sum, const ex &term) {
  if (!is_a<add>(sum))
    return term.is_equal(sum);
  return std::any_of(sum.begin(), sum.end(),
                     [&](const auto &x) { return x.is_equal(term); });
}

// Test direct multiplicities. Never infer a pole of x from 1/(x+y).
bool available(const ex &state, const ex &term, const ex &atom) {
  const auto present = [&](const ex &t, bool pole) {
    const auto matches = [&](const ex &f) {
      if (!is_a<power>(f))
        return !pole && f.is_equal(atom);
      return f.op(0).is_equal(atom) &&
             f.op(1).info(info_flags::negative) == pole;
    };
    if (!is_a<mul>(t))
      return matches(t);
    return std::any_of(t.begin(), t.end(), matches);
  };
  if (present(term, false))
    return true;
  return is_a<add>(state) &&
         std::any_of(state.begin(), state.end(),
                     [&](const ex &t) { return present(t, true); });
}

// Construct the zero polynomial from the recorded indices, independently of
// the candidate enumerator. Subtract its signed multiple from the whole sum.
bool apply_local(ex &state, const RewriteStep &step,
                 const KinematicContext &ctx) {
  const auto term = decode_expression(step.term);
  if (!contains(state, term) || encode_expression(term) != step.term)
    return false;
  const auto &v = step.labels;
  ex lhs, rhs, identity;
  if (step.rule == "schouten") {
    if (v.size() != 5 || !step.conserved.empty() ||
        (v[0] != "spa" && v[0] != "spb") ||
        std::set<std::string>(v.begin() + 1, v.end()).size() != 4 ||
        v[1] >= v[2] || v[3] >= v[4])
      return false;
    const auto b = [&](int i, int j) {
      return v[0] == "spa" ? spa(v[i], v[j]) : spb(v[i], v[j]);
    };
    lhs = b(1, 2);
    rhs = b(3, 4);
    if (encode_expression(lhs) >= encode_expression(rhs))
      return false;
    identity = lhs * rhs + b(1, 3) * b(4, 2) + b(1, 4) * b(2, 3);
  } else if (step.rule == "momentum") {
    if (v.size() != 3 || !ctx.is_massless(v[0]) || !ctx.is_massless(v[2]) ||
        !detail::groups(ctx).count(step.conserved) ||
        !std::binary_search(step.conserved.begin(), step.conserved.end(),
                            v[1]) ||
        v[0] == v[1] || v[1] == v[2])
      return false;
    lhs = spa(v[0], v[1]);
    rhs = spb(v[1], v[2]);
    for (const auto &k : step.conserved)
      identity += spa(v[0], k) * spb(k, v[2]);
  } else {
    return false;
  }
  const auto a = detail::orient(lhs, ctx), b = detail::orient(rhs, ctx);
  if (!available(state, term, a.is_equal(lhs) ? a : -a) ||
      !available(state, term, b.is_equal(rhs) ? b : -b))
    return false;
  state -= ((term / (a * b)) * detail::orient(identity, ctx)).expand();
  return true;
}
} // namespace

bool verify_derivation(const Amplitude &input, const GiNaC::ex &output,
                       const Derivation &proof) {
  try {
    auto current = input.expression;
    auto id = encode_expression(current);
    if (id != proof.source || proof.nonzero != detail::domain(input))
      return false;
    const auto oriented = detail::orient(current, input.context);
    if (!oriented.is_equal(current) &&
        (proof.steps.empty() || proof.steps.front().rule != "orient"))
      return false;
    for (const auto &step : proof.steps) {
      if (id != step.before || step.before == step.after)
        return false;
      if (!step.term.empty()) {
        if (!apply_local(current, step, input.context))
          return false;
      } else if (step.rule == "chart") {
        auto next = decode_expression(step.after);
        if (!detail::check_chart(current, next, input.context, step))
          return false;
        current = next;
      } else {
        if (!step.labels.empty() || !step.conserved.empty())
          return false;
        if (step.rule == "orient")
          current = detail::orient(current, input.context);
        else if (step.rule == "expand")
          current = detail::expand_terms(current);
        else if (step.rule == "factor" || step.rule == "cancel") {
          auto next = step.rule == "factor" ? detail::factor_common(current)
                                            : detail::cancel(current);
          if (step.rule == "factor"
                  ? !detail::expand_terms(current - next).is_zero()
                  : !(current - next).normal().is_zero())
            return false;
          current = next;
        } else {
          return false;
        }
      }
      id = encode_expression(current);
      if (id != step.after)
        return false;
    }
    return id == proof.endpoint && id == encode_expression(output);
  } catch (const std::exception &) {
    return false;
  }
}
} // namespace spinach
