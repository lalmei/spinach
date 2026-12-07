#include <spinach/spinach.hpp>

#include <array>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

using GiNaC::numeric;
using Spinor = std::array<numeric, 2>;

struct Leg {
  Spinor angle;
  Spinor square;
  // All momenta are outgoing and lie in the x-z plane (p_y = 0).
  numeric energy, px, pz;
};

void require_equal(const char *description, const GiNaC::ex &actual,
                   const GiNaC::ex &expected) {
  if (!actual.is_equal(expected)) {
    std::cerr << description << ": expected " << expected << ", got " << actual
              << '\n';
    std::exit(EXIT_FAILURE);
  }
}

numeric determinant(const Spinor &left, const Spinor &right) {
  return left[0] * right[1] - left[1] * right[0];
}

GiNaC::exmap substitutions(const std::array<Leg, 4> &legs) {
  GiNaC::exmap values;
  for (std::size_t i = 0; i < legs.size(); ++i) {
    for (std::size_t j = 0; j < legs.size(); ++j) {
      const auto &p = legs[i];
      const auto &q = legs[j];
      const auto left = std::to_string(i + 1);
      const auto right = std::to_string(j + 1);
      values[spinach::spa(left, right)] = determinant(p.angle, q.angle);
      // With s_ij = <ij>[ji], the square bracket uses the reversed determinant.
      values[spinach::spb(left, right)] = determinant(q.square, p.square);
      values[spinach::sij(left, right)] =
          2 * (p.energy * q.energy - p.px * q.px - p.pz * q.pz);
      require_equal("spinor invariant and Lorentz dot",
                    determinant(p.angle, q.angle) *
                        determinant(p.square, q.square),
                    values.at(spinach::sij(left, right)));
    }
  }
  return values;
}

void check_scattering_point(int a, int b, numeric px, numeric pz,
                            numeric expected_amplitude,
                            numeric expected_ratio) {
  using namespace spinach;

  // Incoming beams have unit energy. The outgoing spinors (a,b) and (b,-a)
  // give opposite spatial momenta and use the same rational normalization.
  const numeric scale(2, a * a + b * b);
  const std::array<Leg, 4> legs{{
      {{1, 0}, {-2, 0}, -1, 0, -1},
      {{0, 1}, {0, -2}, -1, 0, 1},
      {{a, b}, {a * scale, b * scale}, 1, px, pz},
      {{b, -a}, {b * scale, -a * scale}, 1, -px, -pz},
  }};
  const auto values = substitutions(legs);

  // Four-gluon tree amplitude with helicities (--++), stripped of i and g^2.
  const auto angle_amplitude =
      GiNaC::pow(spa("1", "2"), 4) /
      (spa("1", "2") * spa("2", "3") * spa("3", "4") * spa("4", "1"));
  const auto square_amplitude =
      GiNaC::pow(spb("3", "4"), 4) /
      (spb("1", "2") * spb("2", "3") * spb("3", "4") * spb("4", "1"));
  require_equal("angle amplitude",
                simplify_spinor(angle_amplitude).subs(values),
                expected_amplitude);
  require_equal("square amplitude",
                simplify_spinor(square_amplitude).subs(values),
                expected_amplitude);

  const auto angle_identity = spa("1", "2") * spa("3", "4") +
                              spa("1", "3") * spa("4", "2") +
                              spa("1", "4") * spa("2", "3");
  require_equal("amplitude after Schouten cancellation",
                simplify_spinor(angle_amplitude + angle_identity),
                simplify_spinor(angle_amplitude));

  const auto numerator =
      spa("1", "2") * spb("2", "1") + 2 * spa("1", "3") * spb("3", "1");
  const auto mixed_ratio = numerator / (spa("2", "3") * spb("3", "2"));
  const auto converted_ratio = to_mandelstam(mixed_ratio);
  const auto invariant_ratio =
      (sij("1", "2") + 2 * sij("1", "3")) / sij("2", "3");
  require_equal("mixed ratio conversion", converted_ratio.expand(),
                invariant_ratio.expand());
  require_equal("bracket ratio", mixed_ratio.subs(values), expected_ratio);
  require_equal("invariant ratio", converted_ratio.subs(values),
                expected_ratio);
}

} // namespace

int main() {
  check_scattering_point(3, 1, numeric(3, 5), numeric(4, 5), numeric(1, 90),
                         numeric(-8, 9));
  check_scattering_point(2, 1, numeric(4, 5), numeric(3, 5), numeric(1, 20),
                         numeric(-3, 4));
}
