#include <ginac/ginac.h>
#include <spinach/spinach.hpp>

#include <iostream>

int main() {
  using namespace spinach;

  auto expr = spa("1", "2") * spb("2", "1");
  auto reduced = simplify_spinor(expr);

  std::cout << reduced << '\n';
}
