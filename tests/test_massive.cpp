#include <ginac/ginac.h>
#include <spinach/spinach.hpp>

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

void require_equal(const GiNaC::ex &actual, const GiNaC::ex &expected) {
  if (!actual.is_equal(expected)) {
    std::cerr << "expected: " << expected << "\nactual:   " << actual << '\n';
    std::abort();
  }
}

void require_equal(const std::string &actual, const std::string &expected) {
  if (actual != expected) {
    std::cerr << "expected: " << expected << "\nactual:   " << actual << '\n';
    std::abort();
  }
}

void require_true(bool condition, const std::string &message) {
  if (!condition) {
    std::cerr << message << '\n';
    std::abort();
  }
}

} // namespace

int main() {
  using namespace spinach;

  const auto angle = mspa("p", "I", "q", "J");
  const auto parsed_angle = parse_massive_spinor_bracket(angle);
  require_true(parsed_angle.has_value(), "failed to parse massive angle");
  require_true(parsed_angle->kind == MassiveBracketKind::Angle,
               "massive angle parsed with wrong kind");
  require_equal(parsed_angle->left.momentum, "p");
  require_equal(parsed_angle->left.little_group, "I");
  require_equal(parsed_angle->right.momentum, "q");
  require_equal(parsed_angle->right.little_group, "J");

  const auto square = mspb("p", "I", "q", "J");
  const auto parsed_square = parse_massive_spinor_bracket(square);
  require_true(parsed_square.has_value(), "failed to parse massive square");
  require_true(parsed_square->kind == MassiveBracketKind::Square,
               "massive square parsed with wrong kind");

  require_equal(parse_mass(mass("p")).value_or(""), "p");
  const auto epsilon = parse_lg_eps(lg_eps("I", "J"));
  require_true(epsilon.has_value(), "failed to parse little-group epsilon");
  require_equal(epsilon->first, "I");
  require_equal(epsilon->second, "J");

  const auto vector = parse_massive_vector(epsv("p", "I", "J", "mu"));
  require_true(vector.has_value(), "failed to parse massive vector");
  require_equal(vector->momentum, "p");
  require_equal(vector->first_little_group, "I");
  require_equal(vector->second_little_group, "J");
  require_equal(vector->lorentz_index, "mu");

  require_equal(simplify_spinor(mspa("p", "I", "p", "I")), 0);
  require_equal(simplify_spinor(mspb("p", "I", "p", "I")), 0);
  require_equal(simplify_spinor(mspa("p", "I", "p", "J")),
                -mass("p") * lg_eps("I", "J"));
  require_equal(simplify_spinor(mspa("p", "J", "p", "I")),
                mass("p") * lg_eps("I", "J"));
  require_equal(simplify_spinor(mspb("p", "I", "p", "J")),
                mass("p") * lg_eps("I", "J"));
  require_equal(simplify_spinor(mspb("p", "J", "p", "I")),
                -mass("p") * lg_eps("I", "J"));
  require_equal(simplify_spinor(mspa("q", "J", "p", "I")),
                -mspa("p", "I", "q", "J"));
  require_equal(simplify_spinor(mspb("q", "J", "p", "I")),
                -mspb("p", "I", "q", "J"));

  require_equal(simplify_spinor(lg_eps("I", "I")), 0);
  require_equal(simplify_spinor(lg_eps("J", "I")), -lg_eps("I", "J"));
  require_equal(simplify_spinor(epsv("p", "J", "I", "mu")),
                epsv("p", "I", "J", "mu"));
  require_equal(simplify_spinor(mass("p")), mass("p"));

  require_equal(
      to_mandelstam(mspa("p", "I", "q", "J") * mspb("q", "J", "p", "I")),
      mspa("p", "I", "q", "J") * mspb("q", "J", "p", "I"));

  require_equal(format_latex(mspa("p", "I", "q", "J")),
                "\\langle p^{I}\\,q^{J}\\rangle");
  require_equal(format_latex(mspb("p", "I", "q", "J")), "[p^{I}\\,q^{J}]");
  require_equal(format_latex(mass("p")), "m_{p}");
  require_equal(format_latex(lg_eps("I", "J")), "\\epsilon^{IJ}");
  require_equal(format_latex(epsv("p", "I", "J", "mu")),
                "\\varepsilon^{mu}_{p,IJ}");

  std::cout << "massive tests passed\n";
}
