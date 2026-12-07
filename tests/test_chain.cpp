#include <ginac/ginac.h>
#include <spinach/spinach.hpp>

#include <cstdlib>
#include <iostream>
#include <stdexcept>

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

bool segments_equal(const std::vector<spinach::ChainSegment> &lhs,
                    const std::vector<spinach::ChainSegment> &rhs) {
  if (lhs.size() != rhs.size()) {
    return false;
  }
  for (std::size_t idx = 0; idx < lhs.size(); ++idx) {
    if (lhs[idx].kind != rhs[idx].kind || lhs[idx].label != rhs[idx].label) {
      return false;
    }
  }
  return true;
}

void require_parsed_equal(const GiNaC::ex &expr,
                          const spinach::SpinorChain &expected) {
  const auto parsed = spinach::parse_spinor_chain(expr);
  if (!parsed) {
    std::cerr << "failed to parse chain: " << expr << '\n';
    std::abort();
  }
  if (parsed->left != expected.left || parsed->right != expected.right ||
      !segments_equal(parsed->segments, expected.segments)) {
    std::cerr << "parsed chain does not match expectation\n";
    std::abort();
  }
}

template <class Operation> void require_invalid(Operation operation) {
  try {
    operation();
  } catch (const std::invalid_argument &) {
    return;
  }
  std::cerr << "expected std::invalid_argument\n";
  std::abort();
}

} // namespace

int main() {
  using namespace spinach;

  const SpinorChain slash_chain{
      "1", "2", {{ChainSegmentKind::Slash, "P"}}};
  require_parsed_equal(spinor_chain({"1", "P", "2"}), slash_chain);
  require_parsed_equal(chain_slash("1", "P", "2"), slash_chain);

  const auto legacy = make_spinor_symbol(SpinorSymbolKind::Chain, "1|P|2", "");
  require_parsed_equal(legacy, slash_chain);
  require_equal(simplify_spinor(legacy), spinor_chain({"1", "P", "2"}));

  const auto reversed = chain_slash("2", "P", "1");
  require_equal(simplify_spinor(reversed), reversed);
  require_equal(simplify_spinor(chain("2", "1")), -chain("1", "2"));
  require_equal(simplify_spinor(chain("2", "2")), 0);
  require_equal(simplify_spinor(chain_slash("2", "P", "2")),
                chain_slash("2", "P", "2"));

  const auto gamma_unsorted = chain_gamma("1", {"nu", "mu"}, "2");
  require_equal(simplify_spinor(gamma_unsorted), gamma_unsorted);

  const auto mixed =
      make_spinor_chain(SpinorChain{"2",
                                    "1",
                                    {{ChainSegmentKind::Slash, "P"},
                                     {ChainSegmentKind::Gamma, "nu"},
                                     {ChainSegmentKind::Gamma, "mu"}}});
  require_equal(simplify_spinor(mixed), mixed);

  const auto angle = ChainChirality::Angle;
  const auto square = ChainChirality::Square;
  require_equal(expand_massless_chain(chain("j", "i"), angle), spa("j", "i"));
  require_equal(expand_massless_chain(chain("i", "j"), square), spb("i", "j"));
  require_equal(expand_massless_chain(legacy, angle),
                spa("1", "P") * spb("P", "2"));
  require_equal(expand_massless_chain(reversed, square),
                spb("2", "P") * spa("P", "1"));
  require_equal(
      expand_massless_chain(spinor_chain({"i", "p", "q", "j"}), angle),
      spa("i", "p") * spb("p", "q") * spa("q", "j"));
  require_equal(
      expand_massless_chain(spinor_chain({"i", "p", "q", "r", "j"}), square),
      spb("i", "p") * spa("p", "q") * spb("q", "r") * spa("r", "j"));

  // The on-shell Dirac equation and two adjacent identical null slashes vanish.
  require_equal(expand_massless_chain(chain_slash("i", "i", "j"), square), 0);
  require_equal(expand_massless_chain(chain_slash("i", "j", "j"), angle), 0);
  require_equal(
      expand_massless_chain(spinor_chain({"i", "p", "p", "j"}), angle), 0);
  require_invalid([&] { expand_massless_chain(mixed, angle); });
  require_invalid([&] { expand_massless_chain(spa("i", "j"), angle); });
  require_invalid(
      [&] { expand_massless_chain(chain_slash("", "p", "j"), angle); });
  require_invalid(
      [&] { expand_massless_chain(chain_slash("i", "", "j"), angle); });

  require_equal(trace_massless_slashes({}), 4);
  require_equal(trace_massless_slashes({"p", "q", "r"}), 0);
  require_equal(trace_massless_slashes({"p", "q", "r", "p"}), 0);
  require_invalid([] { trace_massless_slashes({"p", "", "r"}); });
  require_equal(
      simplify_spinor(to_mandelstam(trace_massless_slashes({"1", "2"}))),
      2 * sij("1", "2"));
  const auto trace = trace_massless_slashes({"1", "2", "3", "4"});
  require_equal(trace_massless_slashes({"2", "3", "4", "1"}), trace);

  // Real null momenta from Weyl spinors (1,0), (0,1), (1,1), (1,i).
  // Square products are minus the conjugate of the angle determinant.
  // tr(1234) = s12*s34 - s13*s24 + s14*s23 = 1*2 - 1*1 + 1*1.
  const GiNaC::lst point{spa("1", "2") == 1,
                         spb("1", "2") == -1,
                         spa("2", "3") == -1,
                         spb("2", "3") == 1,
                         spa("3", "4") == GiNaC::I - 1,
                         spb("3", "4") == 1 + GiNaC::I,
                         spa("4", "1") == -GiNaC::I,
                         spb("4", "1") == -GiNaC::I};
  require_equal(trace.subs(point), 2);

  const auto chain_expr = spinor_chain({"1", "P", "2"});
  require_equal(simplify_spinor(simplify_spinor(chain_expr)),
                simplify_spinor(chain_expr));
  require_equal(simplify_spinor(chain_expr * spa("2", "1")),
                -chain_expr * spa("1", "2"));

  require_equal(format_latex(chain_slash("1", "P", "2")),
                "\\langle 1|\\slashed{P}|2\\rangle");
  require_equal(format_latex(chain_gamma("1", {"mu"}, "2")),
                "\\langle 1|\\gamma^{mu}|2\\rangle");
  require_equal(format_latex(chain("1", "2")), "\\langle 1|2\\rangle");

  std::cout << "chain tests passed\n";
}
