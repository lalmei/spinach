// Repeat a single exact trace in-process to give a sampling profiler time.
#include <spinach/dirac.hpp>

#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char **argv) {
  if (argc != 2) {
    std::cerr << "usage: profile_slashes iterations\n";
    return 2;
  }
  int iterations = std::stoi(argv[1]);
  if (iterations < 1)
    return 2;
  GiNaC::symbol dimension("D");
  std::vector<spinach::GammaFactor> word;
  for (int i = 0; i < 12; ++i)
    word.push_back({spinach::DiracKind::Slash, "p" + std::to_string(i)});
  for (int i = 0; i < iterations; ++i) {
    auto result = spinach::reduce_dirac_trace(word, dimension);
    if (result.nops() != 10395) {
      std::cerr << "expected 10395 monomials, got " << result.nops() << '\n';
      return EXIT_FAILURE;
    }
  }
}
