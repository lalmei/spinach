#include <ginac/ginac.h>
#include <spinach/spinach.hpp>

#include <iostream>

int main() {
  using namespace spinach;

  const auto basis_term =
      GiNaC::pow(spa("6", "4"), 2) /
      (spa("2", "1") * spa("3", "2") * spa("4", "3") * spa("6", "5"));

  const auto schouten_combination = spa("1", "2") * spa("3", "4") +
                                    spa("1", "3") * spa("4", "2") +
                                    spa("1", "4") * spa("2", "3");

  std::cout << "canonical basis term: " << simplify_spinor(basis_term) << '\n';

  // Standard angle-bracket Schouten combination; simplify_spinor reduces it to 0.
  std::cout << "Schouten combination: "
            << simplify_spinor(schouten_combination) << '\n';
}
