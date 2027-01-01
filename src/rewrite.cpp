#include "rewrite.hpp"
#include <spinach/expression.hpp>
#include <spinach/simplify.hpp>
#include <spinach/symbols.hpp>

#include <algorithm>
#include <stdexcept>

namespace spinach::detail {
using namespace GiNaC;

ex orient(const ex &e, const KinematicContext &context) {
  exmap replacements;
  for (auto it = e.preorder_begin(); it != e.preorder_end(); ++it) {
    if (auto atom = parse_spinor_symbol(*it)) {
      if (context.is_massive(atom->first) || context.is_massive(atom->second))
        throw std::invalid_argument("massive leg in massless amplitude");
      replacements[*it] = simplify_spinor(*it);
    }
  }
  return e.subs(replacements, subs_options::no_pattern);
}

Powers powers(const ex &term) {
  Powers result;
  const auto collect = [&](const ex &f) {
    if (is_a<power>(f))
      result[f.op(0)] = ex_to<numeric>(f.op(1)).to_int();
    else if (!is_a<numeric>(f))
      result[f] = 1;
  };
  if (is_a<mul>(term)) {
    for (const auto &f : term)
      collect(f);
  } else {
    collect(term);
  }
  return result;
}

Labels domain(const Amplitude &input) {
  std::set<std::string> guards;
  exset checked;
  // On a conserved set of n legs the angle and square row spaces are
  // orthogonal, so their ranks sum to at most n. For n < 4 both cannot
  // contain a nonzero 2x2 minor, even on different pairs of legs.
  std::map<Labels, std::set<SpinorSymbolKind>> short_sets;
  for (const auto &legs : groups(input.context))
    if (legs.size() < 4)
      short_sets.try_emplace(legs);
  const auto guard = [&](const ex &x) {
    if (!checked.insert(x).second)
      return;
    const auto value = orient(x, input.context);
    if (value.is_zero())
      throw std::domain_error("identically zero massless denominator");
    if (is_a<numeric>(value))
      return;
    if (!short_sets.empty()) {
      for (const auto &[factor, exponent] : powers(value)) {
        const auto symbol = parse_spinor_symbol(factor);
        if (!symbol)
          continue;
        for (auto &[legs, kinds] : short_sets) {
          if (!std::binary_search(legs.begin(), legs.end(), symbol->first) ||
              !std::binary_search(legs.begin(), legs.end(), symbol->second))
            continue;
          kinds.insert(symbol->kind);
          if (symbol->kind == SpinorSymbolKind::Mandelstam || kinds.size() > 1)
            throw std::domain_error("incompatible nonzero brackets on a "
                                    "conserved two- or three-leg set");
        }
      }
    }
    // Reject readily provable contradictions without promising a general
    // satisfiability test for a variety with arbitrary rational guards.
    const auto atom = parse_spinor_symbol(value);
    if (is_a<add>(value) ||
        (atom && atom->kind == SpinorSymbolKind::Mandelstam)) {
      expand_terms(value);
      if (simplify_spinor(to_mandelstam(value), input.context).is_zero())
        throw std::domain_error(
            "vanishing denominator under spinor identities");
    }
    const auto a = encode_expression(value), b = encode_expression(-value);
    guards.insert(a.size() == b.size()  ? std::min(a, b)
                  : a.size() < b.size() ? a
                                        : b);
  };
  const auto poles = [&](const ex &e) {
    for (auto it = e.preorder_begin(); it != e.preorder_end(); ++it)
      if (is_a<power>(*it) && it->op(1).info(info_flags::negative))
        guard(it->op(0));
  };
  poles(input.expression);
  for (const auto &x : input.nonzero) {
    encode_expression(x);
    guard(x);
    poles(x);
  }
  return {guards.begin(), guards.end()};
}

std::set<Labels> groups(const KinematicContext &context) {
  std::set<Labels> result;
  for (auto set : context.momentum_conservation_sets()) {
    std::sort(set.begin(), set.end());
    if (set.size() >= 2 && !set.front().empty() &&
        std::adjacent_find(set.begin(), set.end()) == set.end() &&
        std::all_of(set.begin(), set.end(), [&](const auto &label) {
          return context.is_massless(label);
        }))
      result.insert(set);
  }
  return result;
}

namespace {
// Conservative distributive work bound before GiNaC allocates the expansion.
std::size_t work(const ex &x) {
  constexpr std::size_t cap = 100000;
  if (!x.nops())
    return 1;
  const bool sum = is_a<add>(x);
  std::size_t count = sum ? 0 : 1;
  if (is_a<power>(x)) {
    const auto base = work(x.op(0));
    if (base == 1)
      return 1;
    const auto n = ex_to<numeric>(x.op(1)).to_int();
    for (int i = 0; i < n && count <= cap; ++i)
      count *= base;
  } else {
    for (const auto &arg : x) {
      const auto size = work(arg);
      count = sum ? count + size : count * size;
      if (count > cap)
        break;
    }
  }
  if (count > cap)
    throw std::length_error("amplitude expansion exceeds work limit");
  return count;
}
} // namespace

ex expand_terms(const ex &expression) {
  work(expression);
  return expression.expand();
}

// Divide only when a whole polynomial pole divides its numerator exactly.
// Do not multiply unrelated propagators together or invert a new pivot.
ex cancel(const ex &x) {
  if (!is_a<mul>(x))
    return x;
  ex numerator = 1, rest = 1;
  std::map<std::string, ex> poles;
  for (const auto &factor : x) {
    if (is_a<power>(factor) && factor.op(1).info(info_flags::negative)) {
      if (is_a<add>(factor.op(0)) &&
          factor.op(0).info(info_flags::rational_polynomial))
        poles.emplace(encode_expression(factor), factor);
      else
        rest *= factor;
    } else {
      numerator *= factor;
    }
  }
  if (poles.empty() || !numerator.info(info_flags::rational_polynomial))
    return x;
  work(numerator);
  for (const auto &entry : poles) {
    const auto &pole = entry.second;
    ex quotient;
    int remaining = -ex_to<numeric>(pole.op(1)).to_int();
    while (remaining && divide(numerator, pole.op(0), quotient)) {
      --remaining;
      numerator = quotient;
    }
    if (remaining)
      rest *= pow(pole.op(0), -remaining);
  }
  return rest * numerator;
}

ex factor_common(const ex &x) {
  if (!is_a<add>(x))
    return x;
  // Extract only factors present on every term, including common poles.
  auto shared = powers(x.op(0));
  for (const auto &term : x) {
    const auto current = powers(term);
    for (auto it = shared.begin(); it != shared.end();) {
      const auto found = current.find(it->first);
      auto &d = it->second;
      if (found == current.end() || (d > 0) != (found->second > 0)) {
        it = shared.erase(it);
      } else {
        d = d > 0 ? std::min(d, found->second) : std::max(d, found->second);
        ++it;
      }
    }
    if (shared.empty())
      return x;
  }
  ex common = 1;
  for (const auto &[base, n] : shared)
    common *= pow(base, n);
  if (common.is_equal(1))
    return x;
  exvector reduced;
  for (const auto &term : x)
    reduced.push_back(term / common);
  return common * add(reduced);
}
} // namespace spinach::detail
