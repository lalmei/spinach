#include <spinach/spinach.hpp>

#include <iostream>

int main() {
  using namespace spinach;
  // Three summands from the five-gluon plateau with the common Laurent
  // prefactor removed. Write Aij=<ij>, Bij=[ij].
  const auto a12 = spa("1", "2"), b24 = spb("2", "4"), b14 = spb("1", "4"),
             b45 = spb("4", "5");
  Amplitude input{spa("1", "5") * b45 * spa("2", "4") * b14 * b45 +
                  a12 * spa("2", "3") * spb("1", "3") * b24 * b45 -
                  a12 * a12 * spb("1", "5") * b24 * b14};
  const std::vector<std::string> legs{"1", "2", "3", "4", "5"};
  for (const auto &leg : legs)
    input.context.assume_massless(leg);
  input.context.assume_momentum_conservation(legs);

  const auto greedy = simplify_amplitude(input);
  SearchOptions options;
  options.explore = true;
  options.seed = 0;
  options.max_depth = 3;
  const auto result = simplify_amplitude(input, options);
  const auto terms = amplitude_score(greedy.expression).terms;
  std::cout << "Greedy " << terms << " terms\nSearch "
            << amplitude_score(input.expression).terms;
  for (const auto &step : result.proof.steps)
    std::cout << " -> " << amplitude_score(decode_expression(step.after)).terms
              << " (" << step.rule << ")";
  std::cout << "\n" << result.termination << "\n";
  if (!verify_derivation(input, result.expression, result.proof) ||
      amplitude_score(result.expression).terms >= terms)
    return 1;
  std::cout << "Verified " << format_latex(result.expression) << '\n';
}
