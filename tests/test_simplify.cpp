#include <ginac/ginac.h>
#include <spinach/spinach.hpp>

#include <cstdlib>
#include <iostream>

namespace {

void require_equal(const GiNaC::ex &actual, const GiNaC::ex &expected) {
  if (!actual.is_equal(expected)) {
    std::cerr << "expected: " << expected << "\nactual:   " << actual << '\n';
    std::abort();
  }
}

} // namespace

int main() {
  using namespace spinach;

  require_equal(simplify_spinor(spa("1", "1")), 0);
  require_equal(simplify_spinor(spb("2", "2")), 0);
  require_equal(simplify_spinor(spa("2", "1")), -spa("1", "2"));
  require_equal(simplify_spinor(spb("3", "1")), -spb("1", "3"));
  require_equal(simplify_spinor(sij("2", "1")), sij("1", "2"));
  require_equal(simplify_spinor(sij("2", "2")), 0);

  // Labels appearing in a sum need not form a conserved event.
  const auto partial_row = sij("1", "2") + sij("1", "3");
  require_equal(simplify_spinor(partial_row), partial_row);

  require_equal(simplify_spinor(spa("1", "1") * spb("2", "3")), 0);
  require_equal(simplify_spinor(spa("2", "1") * spb("3", "1")),
                spa("1", "2") * spb("1", "3"));
  require_equal(simplify_spinor(spa("2", "1") + spb("3", "1")),
                -spa("1", "2") - spb("1", "3"));
  require_equal(simplify_spinor(GiNaC::pow(spa("2", "1"), 2)),
                GiNaC::pow(spa("1", "2"), 2));

  const auto rational_term =
      GiNaC::pow(spa("6", "4"), 2) /
      (spa("2", "1") * spa("3", "2") * spa("4", "3") * spa("6", "5"));
  const auto canonical_rational_term =
      GiNaC::pow(spa("4", "6"), 2) /
      (spa("1", "2") * spa("2", "3") * spa("3", "4") * spa("5", "6"));
  require_equal(simplify_spinor(rational_term), canonical_rational_term);

  const auto once =
      simplify_spinor(rational_term + sij("3", "1") * spb("2", "1"));
  require_equal(simplify_spinor(once), once);

  const auto angle_schouten = spa("1", "2") * spa("3", "4") +
                              spa("1", "3") * spa("4", "2") +
                              spa("1", "4") * spa("2", "3");
  require_equal(simplify_spinor(angle_schouten), 0);
  require_equal(simplify_spinor(angle_schouten + 7), 7);
  const auto spectator = 3 * sij("1", "2") / spb("4", "5");
  require_equal(simplify_spinor(angle_schouten + spectator), spectator);

  const auto square_schouten = spb("1", "2") * spb("3", "4") +
                               spb("1", "3") * spb("4", "2") +
                               spb("1", "4") * spb("2", "3");
  require_equal(simplify_spinor(square_schouten), 0);

  // s_ij = <i j>[j i]
  require_equal(to_mandelstam(spa("1", "2") * spb("2", "1")), sij("1", "2"));
  require_equal(to_mandelstam(spa("2", "1") * spb("1", "2")), sij("1", "2"));
  require_equal(to_mandelstam(spb("2", "1") * spa("1", "2")), sij("1", "2"));
  require_equal(to_mandelstam(2 * spa("1", "2") * spb("2", "1")),
                2 * sij("1", "2"));

  require_equal(to_mandelstam(spa("1", "2") * spb("3", "1")),
                spa("1", "2") * spb("3", "1"));
  require_equal(to_mandelstam(spa("1", "2") * spb("1", "2")),
                spa("1", "2") * spb("1", "2"));

  const auto mandelstam_once =
      simplify_spinor(to_mandelstam(spa("1", "2") * spb("2", "1")));
  require_equal(simplify_spinor(mandelstam_once), mandelstam_once);

  // Sum of bracket products -> sum of Mandelstam invariants
  require_equal(
      to_mandelstam(spa("1", "2") * spb("2", "1") +
                    spa("1", "3") * spb("3", "1")),
      sij("1", "2") + sij("1", "3"));

  // Product with extra bracket factor (non-numeric coefficient)
  require_equal(
      to_mandelstam(spa("1", "2") * spb("2", "1") * spa("3", "4")),
      sij("1", "2") * spa("3", "4"));

  // Multiple convertible pairs in one product
  require_equal(
      to_mandelstam(spa("1", "2") * spb("2", "1") * spa("3", "4") *
                    spb("4", "3")),
      sij("1", "2") * sij("3", "4"));

  // Mixed: convertible pair + non-matching bracket
  require_equal(
      to_mandelstam(spa("1", "2") * spb("2", "1") * spb("3", "4")),
      sij("1", "2") * spb("3", "4"));

  // Symbolic coefficient
  {
    GiNaC::symbol x("x");
    require_equal(to_mandelstam(x * spa("1", "2") * spb("2", "1")),
                  x * sij("1", "2"));
  }

  const auto angle12 = spa("1", "2");
  const auto square21 = spb("2", "1");
  const auto s12 = sij("1", "2");
  require_equal(to_mandelstam(GiNaC::pow(angle12, 3) * square21),
                GiNaC::pow(angle12, 2) * s12);
  require_equal(to_mandelstam(1 / (angle12 * GiNaC::pow(square21, 2))),
                1 / (s12 * square21));
  require_equal(to_mandelstam(angle12 / square21), angle12 / square21);
  require_equal(to_mandelstam(GiNaC::sqrt(angle12) * GiNaC::sqrt(square21)),
                GiNaC::sqrt(angle12) * GiNaC::sqrt(square21));

  const GiNaC::numeric big_power("100000000000000000000");
  require_equal(to_mandelstam(GiNaC::pow(angle12, big_power) *
                              GiNaC::pow(square21, big_power)),
                GiNaC::pow(s12, big_power));
  const auto nested = 1 + spa("3", "4") * spb("4", "3");
  require_equal(
      to_mandelstam(angle12 * square21 * GiNaC::pow(nested, big_power)),
      s12 * GiNaC::pow(1 + sij("3", "4"), big_power));

  std::cout << "simplification tests passed\n";
}
