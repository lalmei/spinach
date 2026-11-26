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

void require_true(bool condition, const char *message) {
  if (!condition) {
    std::cerr << message << '\n';
    std::abort();
  }
}

} // namespace

int main() {
  using namespace spinach;

  KinematicContext context;
  context.assume_massless("p").assume_massive("q").assume_momentum_conservation(
      {"p", "q", "r"});

  require_true(context.is_massless("p"), "p should be massless");
  require_true(context.is_massive("q"), "q should be massive");
  require_true(!context.is_massless("q"), "q should not be massless");
  require_true(context.momentum_conservation_sets().size() == 1,
               "missing momentum-conservation declaration");
  require_true(context.momentum_conservation_sets()[0].size() == 3,
               "momentum-conservation labels not preserved");

  require_equal(simplify_spinor(dot("p", "p")), dot("p", "p"));
  require_equal(simplify_spinor(dot("q", "q")), dot("q", "q"));
  require_equal(simplify_spinor(dot("p", "p"), context), 0);
  require_equal(simplify_spinor(dot("q", "q"), context),
                GiNaC::pow(mass("q"), 2));
  require_equal(simplify_spinor(dot("r", "r"), context), dot("r", "r"));
  require_equal(simplify_spinor(dot("p", "q"), context), dot("p", "q"));

  require_equal(simplify_spinor(2 * dot("p", "p") + dot("q", "q"), context),
                GiNaC::pow(mass("q"), 2));
  require_equal(simplify_spinor(dot("p", epsv("p", "I", "J", "mu")), context),
                0);

  std::cout << "kinematics tests passed\n";
}
