#include <ginac/ginac.h>
#include <spinach/spinach.hpp>

#include <cassert>
#include <iostream>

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

  require_equal(simplify_spinor(spinor_chain({"2", "P", "1"})),
                -spinor_chain({"1", "P", "2"}));
  require_equal(simplify_spinor(chain("2", "1")), -chain("1", "2"));

  const auto gamma_unsorted =
      chain_gamma("1", {"nu", "mu"}, "2");
  const auto gamma_sorted = chain_gamma("1", {"mu", "nu"}, "2");
  require_equal(simplify_spinor(gamma_unsorted), -gamma_sorted);

  const auto mixed =
      make_spinor_chain(SpinorChain{"1",
                                    "2",
                                    {{ChainSegmentKind::Slash, "P"},
                                     {ChainSegmentKind::Gamma, "nu"},
                                     {ChainSegmentKind::Gamma, "mu"}}});
  const auto mixed_canonical = make_spinor_chain(
      SpinorChain{"1",
                  "2",
                  {{ChainSegmentKind::Slash, "P"},
                   {ChainSegmentKind::Gamma, "mu"},
                   {ChainSegmentKind::Gamma, "nu"}}});
  require_equal(simplify_spinor(mixed), -mixed_canonical);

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
