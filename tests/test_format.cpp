#include <ginac/ginac.h>
#include <spinach/spinach.hpp>

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

void require_equal(const std::string &actual, const std::string &expected) {
  if (actual != expected) {
    std::cerr << "expected: " << expected << "\nactual:   " << actual << '\n';
    std::abort();
  }
}

} // namespace

int main() {
  using namespace spinach;

  require_equal(format_latex(spa("1", "2")), "\\langle 1\\,2\\rangle");
  require_equal(format_latex(spb("1", "2")), "[1\\,2]");
  require_equal(format_latex(sij("1", "2")), "s_{12}");
  require_equal(format_latex(spinor_chain({"1", "P", "2"})),
                "\\langle 1|\\slashed{P}|2\\rangle");

  require_equal(format_latex(spa("1", "2") * spb("2", "1")),
                "\\langle 1\\,2\\rangle [2\\,1]");
  require_equal(format_latex(simplify_spinor(spa("1", "2") * spb("2", "1"))),
                "-\\langle 1\\,2\\rangle [1\\,2]");
  require_equal(format_latex(GiNaC::pow(spa("1", "2"), 2)),
                "\\langle 1\\,2\\rangle^{2}");
  require_equal(format_latex(GiNaC::pow(spa("1", "2"), -1)),
                "\\frac{1}{\\langle 1\\,2\\rangle}");

  std::cout << "format tests passed\n";
}
