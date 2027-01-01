#include <spinach/phase_space.hpp>
#include <spinach/spinor.hpp>

#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace {

using namespace spinach;
using GiNaC::I;
using GiNaC::numeric;

void check(bool condition, const char *description) {
  if (!condition) {
    std::cerr << description << '\n';
    std::exit(EXIT_FAILURE);
  }
}

template <class Error, class F> void rejects(F f, const char *description) {
  try {
    f();
  } catch (const Error &) {
    return;
  }
  check(false, description);
}

void test_momenta() {
  // Two crossed beams and a physical final pair with p_y != 0.
  const PhaseSpace point{
      {"1", massless_spinors(-1, 0, 0, -1)},
      {"2", massless_spinors(-1, 0, 0, 1)},
      {"3", massless_spinors(1, 0, numeric(3, 5), numeric(4, 5))},
      {"4", massless_spinors(1, 0, numeric(-3, 5), numeric(-4, 5))},
  };
  check(conserves_momentum(point), "physical momentum conservation");
  const auto &third = point.at("3");
  check(third.angle[0] * third.square[1] == -I * numeric(3, 5),
        "upper right sign of p_y");
  check(evaluate_massless(sij("1", "3"), point) == numeric(-2, 5),
        "Lorentz invariant from crossed beams");
  // A complex null vector with both diagonal entries zero.
  const auto pure = massless_spinors(0, 1, I, 0);
  check(pure.angle[0] * pure.square[1] == numeric(2),
        "nonzero off-diagonal pivot");
  rejects<std::invalid_argument>([] { massless_spinors(1, 0, 0, 0); },
                                 "off-shell vector");
  rejects<std::invalid_argument>([] { massless_spinors(0, 0, 0, 0); },
                                 "zero vector");
  rejects<std::invalid_argument>([&] { conserves_momentum(point, I); },
                                 "complex tolerance");
}

void test_evaluation() {
  // The same momenta with little-group normalizations fixed by hand.
  const PhaseSpace point{
      {"1", {{1, 0}, {-2, 0}}},
      {"2", {{0, 1}, {0, -2}}},
      {"3", {{3, I}, {numeric(3, 5), -I / numeric(5)}}},
      {"4", {{I, 3}, {-I / numeric(5), numeric(3, 5)}}},
  };
  check(conserves_momentum(point), "exact complex momentum sum");
  auto incomplete = point;
  incomplete.erase("4");
  check(!conserves_momentum(incomplete), "missing leg in a conservation sum");
  const auto a12 = spa("1", "2"), b12 = spb("1", "2");
  check(evaluate_massless(b12, point) == numeric(-4), "square orientation");
  check(evaluate_massless(a12 * spb("2", "1") - sij("1", "2"), point).is_zero(),
        "Mandelstam sign");
  const auto denom = a12 * spa("2", "3") * spa("3", "4") * spa("4", "1");
  const auto tree = GiNaC::pow(a12, 4) / denom;
  const auto exact = evaluate_massless(tree, point, {denom});
  check(exact == numeric(1, 90), "four-gluon MHV amplitude");

  const numeric t = numeric(2) + I;
  for (const auto &entry : point) {
    auto scaled = point;
    auto &leg = scaled.at(entry.first);
    for (auto &x : leg.angle)
      x *= t;
    for (auto &x : leg.square)
      x /= t;
    const auto weight = entry.first <= "2" ? 2 : -2;
    check(conserves_momentum(scaled) &&
              evaluate_massless(tree, scaled) == exact * t.power(weight),
          "little-group covariance of MHV amplitude");
  }

  const auto zero = spa("1", "1");
  rejects<std::domain_error>([&] { evaluate_massless(1 / zero, point); },
                             "vanishing denominator");
  rejects<std::domain_error>(
      [&] { evaluate_massless(zero / zero, point, {zero}); },
      "cancelled denominator guard");
  rejects<std::invalid_argument>([&] { evaluate_massless(tree, incomplete); },
                                 "missing label");
  rejects<std::invalid_argument>(
      [&] { evaluate_massless(GiNaC::sqrt(a12), point); }, "fractional power");

  const GiNaC::symbol impostor(GiNaC::ex_to<GiNaC::symbol>(a12).get_name());
  rejects<std::invalid_argument>([&] { evaluate_massless(impostor, point); },
                                 "unregistered lookalike symbol");

  const long digits = GiNaC::Digits;
  GiNaC::Digits = 80;
  const auto floating = approximate_phase_space(point);
  const auto eps = numeric(10).power(-65);
  const auto result = evaluate_massless(tree * spb("1", "3"), floating);
  check(!result.is_crational() && GiNaC::abs(result + I / numeric(225)) < eps,
        "high-precision complex value");
  check(conserves_momentum(floating, eps), "floating momentum conservation");
  GiNaC::Digits = digits;
}

} // namespace

int main() {
  test_momenta();
  test_evaluation();
}
