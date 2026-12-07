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

  const auto s12 = sij("1", "2");
  const auto s13 = sij("1", "3");
  const auto s14 = sij("1", "4");
  const auto s24 = sij("2", "4");
  const auto s34 = sij("3", "4");
  const auto row = s12 + s13 + s14;

  KinematicContext four_point;
  four_point.assume_momentum_conservation({"4", "2", "3", "1"})
      .assume_massless("1")
      .assume_massless("2")
      .assume_massless("3");
  require_equal(simplify_spinor(row, four_point), row);
  four_point.assume_massive("4");
  require_equal(simplify_spinor(row, four_point), row);
  four_point.assume_massless("4");
  require_equal(simplify_spinor(row, four_point), 0);
  require_equal(simplify_spinor(s12, four_point), s34);
  require_equal(simplify_spinor(s12 + s13, four_point), s34 + s24);
  require_equal(simplify_spinor(s12 / s13, four_point), s34 / s24);
  require_equal(simplify_spinor(sij("2", "1") + sij("7", "8"), four_point),
                s34 + sij("7", "8"));
  require_equal(simplify_spinor(s12 - s34, KinematicContext{}), s12 - s34);

  const auto spectator_row = [](const std::string &spectator) {
    return sij("1", spectator) + sij("2", spectator) + sij("3", spectator) +
           sij("4", spectator);
  };
  require_equal(simplify_spinor(spectator_row("5"), four_point),
                spectator_row("5"));
  four_point.assume_massive("5");
  require_equal(simplify_spinor(spectator_row("5"), four_point),
                spectator_row("5"));
  four_point.assume_massless("5").assume_massless("6");
  require_equal(simplify_spinor(spectator_row("5"), four_point), 0);
  require_equal(simplify_spinor(sij("5", "6"), four_point), sij("5", "6"));

  // A second overlapping relation must yield a joint, idempotent basis.
  four_point.assume_momentum_conservation({"1", "2", "3", "5"});
  require_equal(simplify_spinor(s14 - sij("1", "5"), four_point), 0);
  require_equal(simplify_spinor(sij("4", "5"), four_point), 0);
  require_equal(simplify_spinor(sij("4", "6") - sij("5", "6"), four_point), 0);
  const auto reduced = simplify_spinor(s12 + s13, four_point);
  require_equal(simplify_spinor(reduced, four_point), reduced);

  // With p1 = -p2 and p3 = -p4, the mixed invariant s13 = s24 stays free.
  KinematicContext separate;
  for (auto label : {"1", "2", "3", "4"}) {
    separate.assume_massless(label);
  }
  auto reordered = separate;
  separate.assume_momentum_conservation({"1", "2"})
      .assume_momentum_conservation({"3", "4"});
  reordered.assume_momentum_conservation({"4", "3"})
      .assume_momentum_conservation({"2", "1"});
  require_equal(simplify_spinor(s12 + s34, separate), 0);
  require_equal(simplify_spinor(s13, separate), s24);
  require_equal(simplify_spinor(s13, reordered), s24);

  KinematicContext three_point;
  three_point.assume_massless("1").assume_massless("2").assume_massless("3");
  require_equal(simplify_spinor(s12 + s13, three_point), s12 + s13);
  three_point.assume_momentum_conservation({"1", "2", "2", "3"});
  require_equal(simplify_spinor(s12 + s13, three_point), s12 + s13);
  three_point.assume_momentum_conservation({"1", "2", "3"});
  require_equal(simplify_spinor(s12, three_point), 0);

  std::cout << "kinematics tests passed\n";
}
