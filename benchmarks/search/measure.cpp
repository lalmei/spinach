// Run a single reduction in a fresh process on one adapter-generated stream.
#include <spinach/spinach.hpp>

#include <chrono>
#include <ctime>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <sys/resource.h>

int main(int argc, char **argv) {
  using namespace spinach;
  if (argc != 4)
    throw std::invalid_argument("expected stream, leg count and method");
  std::ifstream stream(argv[1]);
  Amplitude input;
  std::string line;
  if (!std::getline(stream, line))
    throw std::runtime_error("missing input stream");
  input.expression = decode_expression(line, &input.nonzero);
  while (std::getline(stream, line)) {
    const auto guard = decode_expression(line, &input.nonzero);
    input.nonzero.push_back(guard);
  }
  std::vector<std::string> legs;
  for (int i = 1; i <= std::stoi(argv[2]); ++i) {
    legs.push_back(std::to_string(i));
    input.context.assume_massless(legs.back());
  }
  input.context.assume_momentum_conservation(legs);
  const std::string mode = argv[3];
  SearchOptions options;
  options.explore = mode == "explore";
  options.max_candidates = mode == "direct" ? 0 : 4000;
  options.max_depth = 48;
  SearchResult result;
  const auto initial = amplitude_score(input.expression);
  using Clock = std::chrono::steady_clock;
  const auto start = Clock::now();
  const auto cpu = std::clock();
  if (mode == "legacy") {
    result.expression = simplify_spinor(input.expression, input.context);
    result.termination = "one_call";
  } else {
    result = simplify_amplitude(input, options);
  }
  const double cpu_ms = 1000.0 * (std::clock() - cpu) / CLOCKS_PER_SEC;
  const auto wall =
      std::chrono::duration<double, std::milli>(Clock::now() - start);
  const auto final = amplitude_score(result.expression);
  struct rusage usage{};
  if (getrusage(RUSAGE_SELF, &usage))
    throw std::runtime_error("getrusage failed");
#ifdef __APPLE__
  const auto kib = usage.ru_maxrss / 1024;
#else
  const auto kib = usage.ru_maxrss;
#endif
  std::cout << mode << ',' << initial.terms << ',' << final.terms << ','
            << final.nodes << ',' << result.candidates << ',' << result.states
            << ',' << result.proof.steps.size() << ',' << result.termination
            << ',' << cpu_ms << ',' << wall.count() << ',' << kib << '\n';
}
