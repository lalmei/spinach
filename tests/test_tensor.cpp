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

  const auto momentum_dot = parse_dot(dot("p", "q"));
  require_true(momentum_dot.has_value(), "failed to parse momentum dot");
  require_true(momentum_dot->left.kind == LorentzOperandKind::Momentum,
               "left dot operand has wrong kind");
  require_true(momentum_dot->right.kind == LorentzOperandKind::Momentum,
               "right dot operand has wrong kind");
  require_equal(momentum_dot->left.momentum, "p");
  require_equal(momentum_dot->right.momentum, "q");

  const auto vector_dot = parse_dot(dot("p", epsv("q", "I", "J", "mu")));
  require_true(vector_dot.has_value(), "failed to parse vector dot");
  require_true(vector_dot->right.kind == LorentzOperandKind::MassiveVector,
               "vector dot operand has wrong kind");
  require_equal(vector_dot->right.momentum, "q");
  require_equal(vector_dot->right.first_little_group, "I");
  require_equal(vector_dot->right.second_little_group, "J");
  require_equal(vector_dot->right.lorentz_index, "mu");

  const auto parsed_metric = parse_metric(metric("mu", "nu"));
  require_true(parsed_metric.has_value(), "failed to parse metric");
  require_equal(parsed_metric->first, "mu");
  require_equal(parsed_metric->second, "nu");

  require_equal(simplify_spinor(dot("q", "p")), dot("p", "q"));
  require_equal(simplify_spinor(dot("p", "p")), dot("p", "p"));
  require_equal(simplify_spinor(metric("nu", "mu")), metric("mu", "nu"));
  require_equal(simplify_spinor(metric("mu", "mu")), metric("mu", "mu"));

  require_equal(
      simplify_spinor(metric("mu", "nu") * epsv("p", "I", "J", "nu")),
      epsv("p", "I", "J", "mu"));
  require_equal(
      simplify_spinor(metric("mu", "nu") * epsv("p", "J", "I", "mu")),
      epsv("p", "I", "J", "nu"));
  require_equal(simplify_spinor(2 * mass("p") * metric("mu", "nu") *
                                epsv("p", "I", "J", "nu")),
                2 * mass("p") * epsv("p", "I", "J", "mu"));
  require_equal(
      simplify_spinor(metric("mu", "mu") * epsv("p", "I", "J", "mu")),
      metric("mu", "mu") * epsv("p", "I", "J", "mu"));
  require_equal(simplify_spinor(metric("mu", "nu") *
                                epsv("p", "I", "J", "nu") *
                                epsv("q", "K", "L", "mu")),
                metric("mu", "nu") * epsv("p", "I", "J", "nu") *
                    epsv("q", "K", "L", "mu"));
  require_equal(simplify_spinor(metric("mu", "nu") *
                                epsv("p", "I", "J", "nu") *
                                dot("p", "p")),
                epsv("p", "I", "J", "mu") * dot("p", "p"));

  require_equal(simplify_spinor(dot("p", epsv("p", "I", "J", "mu"))), 0);
  require_equal(simplify_spinor(dot(epsv("p", "J", "I", "mu"), "p")), 0);
  require_equal(simplify_spinor(dot("p", epsv("q", "J", "I", "mu"))),
                dot("p", epsv("q", "I", "J", "mu")));

  require_equal(format_latex(dot("p", "q")), "p\\cdot q");
  require_equal(format_latex(metric("mu", "nu")), "g^{mu\\,nu}");
  require_equal(format_latex(dot("p", epsv("q", "I", "J", "mu"))),
                "p\\cdot \\varepsilon^{mu}_{q,IJ}");

  const auto candidate = metric("mu", "nu") * epsv("p", "I", "J", "nu");
  const auto contracted = epsv("p", "I", "J", "mu");
  const auto other_mu = epsv("q", "K", "L", "mu");
  const auto other_nu = epsv("q", "K", "L", "nu");
  const GiNaC::symbol scalar("x");
  const auto gamma_mu = chain_gamma("i", {"mu"}, "j");
  for (const GiNaC::ex &ambiguous : GiNaC::exvector{
           GiNaC::pow(other_nu, 2), 1 / other_mu, GiNaC::pow(scalar, other_mu),
           other_mu + epsv("r", "K", "L", "mu"), gamma_mu,
           chain_gamma("i", {"rho", "nu"}, "j"),
           GiNaC::pow(metric("mu", "rho"), 2)}) {
    require_equal(simplify_spinor(candidate * ambiguous),
                  candidate * ambiguous);
  }

  // The gamma index blocks only its own pair. The disjoint metric still
  // contracts, as does a metric next to a scalar with bound indices.
  const auto disjoint = metric("a", "b") * epsv("q", "K", "L", "b");
  require_equal(simplify_spinor(candidate * gamma_mu * disjoint),
                candidate * gamma_mu * epsv("q", "K", "L", "a"));
  const auto scalar_dot = dot("p", other_mu);
  const auto slashes = chain_slash("mu", "nu", "j");
  require_equal(simplify_spinor(candidate * scalar_dot * slashes),
                contracted * scalar_dot * slashes);

  const auto native =
      GiNaC::indexed(scalar, GiNaC::varidx(GiNaC::symbol("mu"), 4));
  require_equal(simplify_spinor(candidate * native), candidate * native);

  std::cout << "tensor tests passed\n";
}
