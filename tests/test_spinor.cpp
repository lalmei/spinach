#include <ginac/ginac.h>
#include <spinach/spinach.hpp>
#include <spinach/symbols.hpp>

#include <cassert>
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

  GiNaC::symbol p("p");
  GiNaC::symbol q("q");

  require_equal(spa("1", "2"), spa("1", "2"));
  require_equal(spb("1", "2"), spb("1", "2"));
  require_equal(sij("1", "2"), sij("1", "2"));
  require_equal(spa(p, q), spa("p", "q"));

  const auto left_comma = spa("a,b", "c");
  const auto right_comma = spa("a", "b,c");
  const auto left = parse_spinor_symbol(left_comma);
  const auto right = parse_spinor_symbol(right_comma);
  if (left_comma.is_equal(right_comma) || !left || !right ||
      left->first != "a,b" || left->second != "c" ||
      right->first != "a" || right->second != "b,c") {
    std::cerr << "comma-containing labels failed to round-trip\n";
    return 1;
  }
  require_equal(left_comma, spa("a,b", "c"));

  const auto chain = spinor_chain({"1", "P", "2"});
  assert(!chain.is_zero());
  require_equal(simplify_spinor(spinor_chain({"2", "P", "1"})),
                spinor_chain({"2", "P", "1"}));
  require_equal(simplify_spinor(chain * spa("2", "1")), -chain * spa("1", "2"));

  std::cout << "spinor API tests passed\n";
}
