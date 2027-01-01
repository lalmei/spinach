#include <spinach/spinach.hpp>

#include <stdexcept>

namespace {
using namespace spinach;
using GiNaC::ex;
using GiNaC::pow;

void check(bool ok, const char *what) {
  if (!ok)
    throw std::runtime_error(what);
}

template <class E> void reject(const Amplitude &input) {
  try {
    simplify_amplitude(input);
  } catch (const E &) {
    return;
  }
  throw std::runtime_error("invalid amplitude accepted");
}

void rational_rules() {
  const auto a = spa("1", "2"), b = spa("1", "3"), c = spa("1", "4");
  const auto d = spa("2", "3"), e = spa("2", "4"), f = spa("3", "4");
  const auto x = a * f, y = b * e, z = c * d;
  const auto zero = simplify_amplitude({x - y + z});
  check(zero.expression.is_zero() && zero.proof.steps.size() == 1, "Schouten");
  const Amplitude fractions{1 / y - 1 / z};
  auto r = simplify_amplitude(fractions);
  check(r.expression.is_equal(-x / (y * z)) && r.proof.nonzero.size() == 4,
        "common denominator without pivot assumption");
  check(verify_derivation(fractions, r.expression, r.proof), "fraction replay");
  // Setting <12> to zero is permitted. Both original denominators survive.
  const PhaseSpace p{{"1", {{1, 0}, {1, 0}}},
                     {"2", {{2, 0}, {1, 1}}},
                     {"3", {{1, 1}, {1, 2}}},
                     {"4", {{1, 2}, {1, 3}}}};
  std::vector<ex> guards;
  for (const auto &guard : r.proof.nonzero)
    guards.push_back(decode_expression(guard));
  check(evaluate_massless(r.expression, p, guards).is_zero(),
        "no gratuitous pole");

  const Amplitude polynomial{(a * a - b * b) / (a - b)};
  r = simplify_amplitude(polynomial);
  check(r.expression.is_equal(a + b) &&
            r.proof.steps.front().rule == "cancel" &&
            r.proof.nonzero.size() == 1,
        "polynomial cancellation");
  const Amplitude worse{(pow(a, 5) - pow(b, 5)) / (a - b)};
  check(simplify_amplitude(worse).expression.is_equal(worse.expression),
        "refuse expensive polynomial quotient");
  for (const auto &expr :
       {(1 / a + b) / (c + d), (a + b) / (1 / c + d), 1 / a + 1 / (a + b)}) {
    r = simplify_amplitude({expr});
    check((r.expression - expr).normal().is_zero(), "nested rational pole");
  }
  r = simplify_amplitude({a * b + a * c});
  check(r.expression.is_equal(a * (b + c)) &&
            r.proof.steps.back().rule == "factor",
        "factor common numerator");
  r = simplify_amplitude({spa("2", "1") / a});
  check(r.expression.is_equal(-1) && r.proof.nonzero.size() == 1 &&
            r.proof.steps.front().rule == "orient",
        "antisymmetry preserves guard");
  reject<std::domain_error>({1 / spa("1", "1")});
  reject<std::domain_error>({1 / (x - y + z)});
  reject<std::domain_error>({1, {}, {0}});
  reject<std::length_error>({pow(a + b, 30)});
  reject<std::invalid_argument>({mass("x")});
  Amplitude massive{a};
  auto unchanged = simplify_amplitude(massive);
  massive.context.assume_massive("1");
  reject<std::invalid_argument>(massive);
  check(!verify_derivation(massive, a, unchanged.proof),
        "invalid zero-step domain");
}

void context_and_budget() {
  Amplitude input{spa("1", "2") * spb("2", "4") +
                  spa("1", "3") * spb("3", "4")};
  const auto off = simplify_amplitude(input);
  check(!off.expression.is_zero(), "no implicit conservation");
  input.context.assume_momentum_conservation({"3", "1", "4", "2"});
  for (auto i : {"1", "2", "3"})
    input.context.assume_massless(i);
  check(!simplify_amplitude(input).expression.is_zero(), "missing mass shell");
  input.context.assume_massless("4");
  const auto reduced = simplify_amplitude(input);
  check(reduced.expression.is_zero(), "projected momentum");
  const auto &proof = reduced.proof;
  check(proof.steps.size() == 1 && proof.steps[0].rule == "momentum",
        "explicit projection proof");
  check(!verify_derivation({input.expression}, 0, proof), "missing context");
  check(!verify_derivation(input, 1, proof), "wrong endpoint");
  auto corrupt = proof;
  corrupt.steps.front().labels[1] = "4";
  check(!verify_derivation(input, 0, corrupt), "wrong pivot");
  corrupt = proof;
  corrupt.steps.clear();
  check(!verify_derivation(input, 0, corrupt), "missing step");

  SearchOptions options;
  options.max_candidates = 0;
  auto result = simplify_amplitude(input, options);
  check(result.candidates == 0 && result.termination == "candidate_limit" &&
            !result.expression.is_zero(),
        "zero candidate budget");
  options.max_candidates = 1;
  options.max_depth = 0;
  result = simplify_amplitude(input, options);
  check(result.candidates == 0 && result.termination == "depth_limit",
        "zero depth");
  options.max_depth = 1;
  options.explore = true;
  int calls = 0;
  options.policy = [&](const ex &, const RewriteStep &step, AmplitudeScore) {
    ++calls;
    check(!step.before.empty() && !step.after.empty(), "policy state");
    return -100;
  };
  result = simplify_amplitude(input, options);
  check(calls == 1 && result.candidates == 1 && result.expression.is_zero() &&
            verify_derivation(input, 0, result.proof) && calls == 1,
        "policy is advisory");
}

void short_domains() {
  const auto a = spa("1", "2"), b = spb("2", "3");
  Amplitude input{1 / (a * b)};
  const auto unrestricted = simplify_amplitude(input);
  for (auto i : {"1", "2", "3", "4"})
    input.context.assume_massless(i);
  input.context.assume_momentum_conservation({"1", "2", "3"});
  reject<std::domain_error>(input);
  check(!verify_derivation(input, unrestricted.expression, unrestricted.proof),
        "empty three-point domain in replay");
  reject<std::domain_error>({1, input.context, {a * b}});
  reject<std::domain_error>({1 / a, input.context, {spb("1", "2")}});
  // Each complex three-point branch separately is allowed. A spectator
  // bracket says nothing about the rank of the internal dotted rows.
  for (const auto &guard : {a, b})
    simplify_amplitude({1, input.context, {guard}});
  simplify_amplitude({1 / a, input.context, {spb("2", "4")}});
  input.context.assume_momentum_conservation({"1", "2"});
  reject<std::domain_error>({1, input.context, {sij("1", "2")}});
}

// Deliberately inhomogeneous, with a single admissible basis and two
// channels. The projection is zero for any value of either determinant.
void chart_rules() {
  const auto A = spa("a", "b"), B = spb("c", "d"), C = spa("e", "f");
  Amplitude input;
  const std::vector<std::string> legs{"a", "b", "c", "d", "e", "f"};
  input.context.assume_momentum_conservation(legs);
  ex zero = 0, polynomial = 0;
  for (const auto &i : legs) {
    input.context.assume_massless(i);
    if (i != "a" && i != "f")
      zero += spa("a", i) * spb(i, "f");
  }
  for (int i = 0; i < 6; ++i)
    polynomial += pow(C, i);
  input.expression =
      (zero * polynomial * (1 + 1 / (A + B)) / (A * B) + A).expand();
  SearchOptions options;
  options.max_candidates = 0;
  auto result = simplify_amplitude(input, options);
  auto proof = result.proof;
  check(result.expression.is_equal(A) && proof.steps.size() == 1 &&
            proof.steps.front().rule == "chart" && proof.nonzero.size() == 3 &&
            verify_derivation(input, A, proof),
        "exact chart lift");
  auto altered = proof;
  altered.steps.front().labels[1] = "c";
  check(!verify_derivation(input, A, altered), "mutated chart frame");
  altered = proof;
  altered.steps.front().conserved.pop_back();
  check(!verify_derivation(input, A, altered), "mutated chart context");
  // Forge consistent state strings. Even a valid zero on a smaller
  // domain must be rejected if it introduces an unguarded pole.
  for (const auto &bad : {A + 1, A + zero / C}) {
    altered = proof;
    altered.endpoint = altered.steps.front().after = encode_expression(bad);
    check(!verify_derivation(input, bad, altered), "forged chart equation");
  }
  input.context = {};
  check(
      !verify_derivation(input, A, proof) &&
          amplitude_score(simplify_amplitude(input, options).expression).terms >
              32,
      "chart needs declared massless conservation");
}
} // namespace

int main() {
  rational_rules();
  context_and_budget();
  short_domains();
  chart_rules();
}
