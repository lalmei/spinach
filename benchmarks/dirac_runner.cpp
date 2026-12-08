// Driver for dirac_bench.py's generated trace batches.
#include <array>
#include <fstream>
#include <iostream>
#include <set>
#include <spinach/dirac.hpp>
#include <spinach/tensor.hpp>
#include <sstream>
#include <stdexcept>

using namespace spinach;

static void run_batch(char **argv) {
  GiNaC::symbol D("D"), eps("eps"), mass("m");
  const GiNaC::ex dimension =
      std::string(argv[2]) == "eps" ? GiNaC::ex(2 - 2 * eps) : GiNaC::ex(D);
  std::ifstream in(argv[1]);
  if (!in)
    throw std::runtime_error("cannot open batch");
  std::set<std::string> momenta, indices;
  std::array<std::string, 4> frame{"e0", "e1", "e2", "e3"};
  std::vector<WeightedTrace> paired_terms, hv_terms;
  std::string line;
  while (std::getline(in, line)) {
    std::istringstream row(line);
    int weight, mass_power;
    std::string mode, factor;
    if (!(row >> weight >> mass_power >> mode))
      throw std::runtime_error("invalid batch line");
    std::vector<GammaFactor> word;
    while (row >> factor) {
      if (factor == "5")
        word.push_back({DiracKind::Gamma5, ""});
      else if (factor.front() == '@') {
        indices.insert(factor.substr(1));
        word.push_back({DiracKind::Index, factor.substr(1)});
      } else {
        momenta.insert(factor);
        word.push_back({DiracKind::Slash, factor});
      }
    }
    WeightedTrace term{weight * GiNaC::pow(mass, mass_power), std::move(word)};
    if (mode == "hv") {
      momenta.insert(frame.begin(), frame.end());
      hv_terms.push_back(std::move(term));
    } else if (mode == "paired") {
      paired_terms.push_back(std::move(term));
    } else {
      throw std::runtime_error("unknown gamma5 scheme");
    }
  }
  const auto sum = reduce_dirac_sum(std::move(paired_terms), dimension) +
                   reduce_dirac_sum(std::move(hv_terms), dimension, frame);
  if (std::string(argv[3]) == "verify") {
    // Translate public tensor atoms to FORM syntax for an exact difference.
    GiNaC::exmap names;
    for (const auto &p : momenta) {
      for (const auto &q : momenta)
        names[dot(p, q)] =
            GiNaC::symbol("(" + std::min(p, q) + "." + std::max(p, q) + ")");
      for (const auto &i : indices)
        names[indexed_momentum(p, i)] = GiNaC::symbol(p + "(" + i + ")");
    }
    for (const auto &i : indices)
      for (const auto &j : indices)
        names[metric(i, j)] = GiNaC::symbol("d_(" + i + "," + j + ")");
    names[GiNaC::I] = GiNaC::symbol("i_");
    auto print_term = [&](const GiNaC::ex &term) {
      std::cout << "+(" << term.subs(names, GiNaC::subs_options::no_pattern)
                << ")\n";
    };
    if (GiNaC::is_a<GiNaC::add>(sum))
      for (size_t i = 0; i < sum.nops(); ++i)
        print_term(sum.op(i));
    else
      print_term(sum);
  }
}

int main(int argc, char **argv) {
  if (argc != 4 && argc != 5) {
    std::cerr << "usage: dirac_runner input D|eps time|verify [iterations]\n";
    return 2;
  }
  const int iterations = argc == 5 ? std::stoi(argv[4]) : 1;
  if (iterations < 1)
    return 2;
  for (int i = 0; i < iterations; ++i)
    run_batch(argv);
}
