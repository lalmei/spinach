#include <spinach/spinach.hpp>

#include <cstdlib>
#include <iostream>

namespace {
void check(const char *label, const GiNaC::ex &residual) {
  const auto result = residual.expand().simplify_indexed().normal();
  if (!result.is_zero()) {
    std::cerr << label << ": residual " << result << '\n';
    std::exit(1);
  }
}
} // namespace

int main() {
  using namespace GiNaC;
  symbol eps("epsilon"), i("i"), j("j"), k("k"), born("B"), u("u");
  spinach::TransverseSpace space(eps);
  const ex n = 2 - 2 * eps;
  const auto I = space.index(i), J = space.index(j), K = space.index(k);
  const ex moment = space.average_unit_dyad(i, j);
  check("metric trace", space.metric(i, i) - n);
  check("metric symmetry", space.metric(i, j) - space.metric(j, i));
  check("unit normalization", space.average_unit_dyad(i, i) - 1);

  // Cij_C3, source-r axial representative: b1 is minus the Euclidean
  // unit dyad projected on the Born tensor. The slow Born trace B is fixed.
  const ex B = indexed(born, K, K);
  const ex b1 = -(moment * indexed(born, I, J)).simplify_indexed();
  check("axial Born term B + n <b1>", B + n * b1);

  // u.R = 0 implies u^2 = -|u_perp|^2 even when u.K is nonzero.
  // Cross-multiply the normalized projection kappa by |u_perp|^2.
  const ex norm2 = indexed(u, K) * indexed(u, K);
  const ex projection = (moment * indexed(u, I) * indexed(u, J)).simplify_indexed();
  check("slow dyad term -1 + n <kappa>", -norm2 + n * projection);

  // A premature n -> 2 in the kernel leaves opposite evanescent residuals.
  check("Born four-dimensional control", B + 2 * b1 + eps * B / (1 - eps));
  check("dyad four-dimensional control", -norm2 + 2 * projection - eps * norm2 / (1 - eps));
}
