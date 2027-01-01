#include <spinach/chain.hpp>
#include <spinach/expression.hpp>
#include <spinach/phase_space.hpp>
#include <spinach/search.hpp>
#include <spinach/simplify.hpp>
#include <spinach/spinor.hpp>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace spinach;
using GiNaC::ex;
using GiNaC::I;
using GiNaC::numeric;
using std::to_string;

void require(bool condition, const std::string &message) {
  if (!condition)
    throw std::runtime_error(message);
}

// Two independent rational points on complexified massless phase space.
// λ_i=(1,t_i). Solve both rows of sum_i λ_i tildeλ_i = 0 for the last pair.
PhaseSpace tree_point(int n, int sample) {
  const int t[][6] = {{1, 3, 8, 11, 16, 22}, {2, 5, 7, 9, 15, 21}};
  PhaseSpace point;
  const int seed = sample + 3;
  for (int i = 1; i <= n; ++i) {
    auto &leg = point[to_string(i)];
    leg.angle = {1, t[sample][i - 1]};
    if (i <= n - 2)
      leg.square = {i * i + seed, 3 * i - seed};
  }
  for (int j = 0; j < 2; ++j) {
    numeric sum = 0, weighted = 0;
    for (int i = 1; i <= n - 2; ++i) {
      const auto value = point.at(to_string(i)).square[j];
      sum += value;
      weighted += t[sample][i - 1] * value;
    }
    const numeric last = (weighted - t[sample][n - 2] * sum) /
                         (t[sample][n - 2] - t[sample][n - 1]);
    point.at(to_string(n)).square[j] = last;
    point.at(to_string(n - 1)).square[j] = -sum - last;
  }
  require(conserves_momentum(point), "tree momentum");
  return point;
}

ex parke_taylor(const std::string &second) {
  return GiNaC::pow(spa("1", second), 4) /
         (spa("1", "2") * spa("2", "3") * spa("3", "4") * spa("4", "5") *
          spa("5", "1"));
}

// Two split-helicity BCFW residues. In our [ij] convention s_ij=<ij>[ji].
// The public split packet has half this normalization (unlike tree6_opaque).
ex split_six() {
  auto sandwich = [](int i, int j, int k, int l) {
    return spa(to_string(i), to_string(j)) * spb(to_string(j), to_string(l)) +
           spa(to_string(i), to_string(k)) * spb(to_string(k), to_string(l));
  };
  const auto s234 = sij("2", "3") + sij("2", "4") + sij("3", "4");
  const auto s345 = sij("3", "4") + sij("3", "5") + sij("4", "5");
  return (GiNaC::pow(sandwich(1, 2, 3, 4), 3) /
              (s234 * spb("2", "3") * spb("3", "4") * spa("5", "6") *
               spa("6", "1")) +
          GiNaC::pow(sandwich(3, 4, 5, 6), 3) /
              (s345 * spb("6", "1") * spb("1", "2") * spa("3", "4") *
               spa("4", "5"))) /
         sandwich(5, 3, 4, 2);
}

// A second chart for the compact split-helicity result. Bases (1,5)
// and (3,4) differ from the solver's (1,5) and (2,4). Keep both scales
// free. This oracle knows the two BCFW residues but no reduction rules.
void check_six_chart(const ex &compact) {
  using namespace GiNaC;
  symbol A("A"), B("B"), a("a"), b("b"), c("c"), d("d"), e("e"), f("f"), g("g"),
      h("h"), u("u"), v("v"), w("w"), z("z");
  const std::array<ex, 6> x{1, a, b, c, 0, d}, y{0, e, f, g, 1, h},
      r{-a * u - b - d * w, u, 1, 0, -e * u - f - h * w, w},
      s{-a * v - c - d * z, v, 0, 1, -e * v - g - h * z, z};
  exmap chart;
  for (int i = 0; i < 6; ++i)
    for (int j = 0; j < 6; ++j) {
      const auto p = to_string(i + 1), q = to_string(j + 1);
      chart[spa(p, q)] = A * (x[i] * y[j] - y[i] * x[j]);
      chart[spb(p, q)] = B * (r[i] * s[j] - s[i] * r[j]);
    }
  // Complementary channels s234=s156 and s345=s126 on this chart.
  const auto invariant = [](const char *i, const char *j) {
    return -spa(i, j) * spb(i, j);
  };
  const ex P = invariant("1", "5") + invariant("1", "6") + invariant("5", "6");
  const ex Q = invariant("1", "2") + invariant("1", "6") + invariant("2", "6");
  const ex U = spb("2", "3") * spb("3", "4") * spa("5", "6") * spa("1", "6");
  const ex V = spb("1", "6") * spb("1", "2") * spa("3", "4") * spa("4", "5");
  const ex H = spa("5", "3") * spb("3", "2") + spa("5", "4") * spb("4", "2");
  const ex X = spa("1", "2") * spb("2", "4") + spa("1", "3") * spb("3", "4");
  const ex Y = spa("3", "4") * spb("4", "6") + spa("3", "5") * spb("5", "6");
  // Clear all displayed poles before substitution. Both BCFW residues
  // carry one reversed bracket (61), hence two plus signs below.
  const ex pivots = pow(spa("1", "5"), 4) * pow(spb("2", "4"), 3);
  const auto project = [&](const ex &t) {
    require(t.info(info_flags::rational_polynomial),
            "unaccounted six-point pole");
    return t.subs(chart, subs_options::no_pattern).expand();
  };
  exvector terms;
  for (const auto &term : compact.expand())
    terms.push_back(project(pivots * P * Q * U * V * term));
  const ex residual = 2 * project(H) * add(terms) +
                      project(pivots) * (pow(project(X), 3) * project(Q * V) +
                                         pow(project(Y), 3) * project(P * U));
  require(residual.expand().is_zero(), "symbolic six-point BCFW identity");
}

// Exact independent five-point oracle. Work in the bases λ1,λ2 and
// tildeλ3,tildeλ4, retaining their arbitrary determinants A and B.
// All other components are free except tildeλ1,tildeλ2, fixed by momentum
// conservation. A rational identity on this dense chart extends wherever
// both sides are defined. No such chart restriction enters the simplifier.
void check_five_chart(const ex &difference) {
  GiNaC::symbol A("A"), B("B"), a("a"), b("b"), c("c"), d("d"), e("e"), f("f"),
      u("u"), v("v");
  const std::array<ex, 5> x{1, 0, a, b, c}, y{0, 1, d, e, f};
  const std::array<ex, 5> r{-a - c * u, -d - f * u, 1, 0, u},
      s{-b - c * v, -e - f * v, 0, 1, v};
  GiNaC::exmap chart;
  for (int i = 0; i < 5; ++i) {
    for (int j = 0; j < 5; ++j) {
      const auto p = to_string(i + 1), q = to_string(j + 1);
      chart[spa(p, q)] = A * (x[i] * y[j] - x[j] * y[i]);
      chart[spb(p, q)] = B * (r[j] * s[i] - r[i] * s[j]);
    }
  }
  require(difference.subs(chart, GiNaC::subs_options::no_pattern)
              .normal()
              .is_zero(),
          "five-gluon identity on symbolic chart");
}

void check_tree(const char *path, const ex &reference,
                const std::string &helicities, std::size_t expected_guards) {
  std::ifstream input(path);
  require(input.good(), std::string("Missing fixture ") + path);
  std::vector<ex> guards;
  std::string text;
  std::getline(input, text);
  const auto source = decode_expression(text, &guards);
  require(!guards.empty(), "missing source poles");
  std::size_t extra = 0;
  while (std::getline(input, text)) {
    const auto guard = decode_expression(text, &guards);
    guards.push_back(guard);
    ++extra;
  }
  require(extra == expected_guards, "missing packet guards");
  if (helicities.size() == 5)
    check_five_chart(source - reference);
  Amplitude amplitude{source, {}, guards};
  std::vector<std::string> labels;
  for (std::size_t i = 1; i <= helicities.size(); ++i) {
    labels.push_back(to_string(i));
    amplitude.context.assume_massless(labels.back());
  }
  amplitude.context.assume_momentum_conservation(labels);
  std::vector<ex> outputs{simplify_spinor(source, amplitude.context)};
  for (bool explore : {false, true}) {
    SearchOptions options;
    options.explore = explore;
    options.max_candidates =
        helicities.size() == 5 || std::getenv("SPINACH_FULL_SEARCH") ? 4000
                                                                     : 100;
    options.max_depth = 48;
    const auto result = simplify_amplitude(amplitude, options);
    require(result.candidates <= options.max_candidates &&
                verify_derivation(amplitude, result.expression, result.proof),
            "tree replay");
    if (explore && helicities.size() == 5)
      require(result.expression.is_equal(simplify_spinor(reference)),
              "five-gluon compact endpoint");
    if (helicities.size() == 6) {
      const auto &steps = result.proof.steps;
      auto it =
          std::find_if(steps.begin(), steps.end(),
                       [](const RewriteStep &s) { return s.rule == "chart"; });
      require(it != steps.end() && result.proof.nonzero.size() == 41 &&
                  amplitude_score(source).terms == 634 &&
                  amplitude_score(decode_expression(it->after)).terms == 50,
              "split chart count and guard set");
      const auto terms = amplitude_score(result.expression).terms;
      if (options.max_candidates == 4000) {
        require(terms == (explore ? 39u : 40u), "split full-budget count");
        const auto expanded = result.expression.expand();
        require(expanded.ldegree(spa("1", "5")) == -4 &&
                    expanded.ldegree(spb("2", "4")) == -3,
                "split pivot pole orders");
      } else {
        require(terms <= 50, "split bounded reduction");
      }
      if (explore)
        check_six_chart(result.expression);
    }
    outputs.push_back(result.expression);
  }
  for (int sample = 0; sample < 2; ++sample) {
    auto point = tree_point(helicities.size(), sample);
    const numeric value = evaluate_massless(source, point, guards);
    require(!value.is_zero() && value == evaluate_massless(reference, point),
            path);
    for (const auto &output : outputs)
      require(evaluate_massless(output, point, guards) == value,
              "tree reduction");
    for (std::size_t i = 0; i < helicities.size(); ++i) {
      auto scaled = point;
      auto &leg = scaled.at(to_string(i + 1));
      for (auto &component : leg.angle)
        component *= 2;
      for (auto &component : leg.square)
        component /= 2;
      const numeric factor = helicities[i] == '-' ? numeric(4) : numeric(1, 4);
      for (const auto &expression : {source, outputs.back()})
        require(evaluate_massless(expression, scaled, guards) == value * factor,
                std::string(path) + " little-group weight at leg " +
                    to_string(i + 1));
    }
  }
}

ex double_slash(const std::string &left, const std::string &right, int p,
                int q) {
  ex sum = 0;
  for (int a : {p, p + 1})
    for (int b : {q, q + 1})
      sum += expand_massless_chain(
          spinor_chain({left, to_string(a), to_string(b), right}),
          ChainChirality::Angle);
  return sum;
}

numeric bar(const numeric &z) { return z.real() - I * z.imag(); }

numeric norm2(const numeric &z) { return z * bar(z); }

void check_clusters() {
  // Prygarin et al., arXiv:2612.46098, (A.1). First use future-pointing
  // momenta so [ij] = conjugate(<ji>). Cross only the dotted spinors below.
  const std::array<std::array<numeric, 2>, 6> lambda{{{0, 22},
                                                      {8, 0},
                                                      {5, -1 - I},
                                                      {7, -2 + I},
                                                      {1, 17 - 7 * I},
                                                      {3, -12 + 3 * I}}};
  PhaseSpace physical;
  for (std::size_t i = 0; i < lambda.size(); ++i) {
    const auto &l = lambda[i];
    physical[to_string(i + 1)] = {l, {bar(l[0]), bar(l[1])}};
  }
  auto outgoing = physical;
  for (const auto *label : {"2", "5", "6"})
    for (auto &component : outgoing.at(label).square)
      component = -component;
  require(conserves_momentum(outgoing), "p2 + Q = p1 + P");
  require(evaluate_massless(spb("3", "2"), physical) == -8 + 8 * I,
          "square convention");

  const auto pq = double_slash("2", "6", 3, 5),
             qp = double_slash("1", "3", 5, 3);
  const auto ratio =
      sij("3", "4") * sij("5", "6") * spa("2", "3") * spa("1", "6") / (pq * qp);
  const numeric rho = evaluate_massless(ratio, physical, {pq, qp});
  // Independent 2x2 contraction λ_i^T ε P adj(Q) λ_j, in (+,-,perp)
  // components P=(74,7,-19+2i), Q=(10,491,-19+2i), P²=153, Q²=4545.
  require(evaluate_massless(pq, physical) == -192384 + 16152 * I &&
              evaluate_massless(qp, physical) == 8514 - 29568 * I,
          "A.1 ordered chains");
  require(rho == (15905295 - 23816943 * I) / 327646309 &&
              rho == evaluate_massless(ratio, outgoing),
          "A.3 finite-gap ratio");
  // B.1, computed independently from the signed light-cone invariants.
  const numeric U = numeric(-30976) * (-17141) / (numeric(-19004) * (-25540));
  const numeric V = numeric(153) * (-4356) / (numeric(-25540) * (-295));
  const numeric W = numeric(4545) * (-128) / (numeric(-19004) * (-295));
  const numeric v = V / (V - 1), w = W / (W - 1);
  require(norm2(rho) == v * w && norm2(1 - rho) == U * (1 - v) * (1 - w),
          "B.1 cross ratios");

  // E.2–E.3 at seven points. Replace legs 3,4 by three null legs via a
  // real isometry with columns (1,2,-2)/3 and (2,1,2)/3, preserving P.
  PhaseSpace seven = outgoing;
  seven.erase("3");
  seven.erase("4");
  std::array<numeric, 3> zeta;
  for (int i = 0; i < 3; ++i) {
    constexpr int u[] = {1, 2, -2}, vcol[] = {2, 1, 2};
    const numeric a = numeric(5 * u[i] + 7 * vcol[i], 3);
    const numeric b = (u[i] * lambda[2][1] + vcol[i] * lambda[3][1]) / 3;
    seven[to_string(7 + i)] = {{a, b}, {a, bar(b)}};
    zeta[i] = b / a;
  }
  require(conserves_momentum(seven), "seven-point conservation");
  const numeric q = -19 + 2 * I;
  const auto X = [](numeric plus, numeric minus, numeric transverse,
                    numeric z) {
    return (minus - transverse * bar(z)) / (bar(transverse) - plus * bar(z));
  };
  const auto &first = seven.at("7").angle;
  const numeric plus = 74 - norm2(first[0]), minus = 7 - norm2(first[1]);
  const numeric rest = q - first[0] * first[1];
  const numeric whole = X(74, 7, q, 0) - X(74, 7, q, zeta[0]);
  const numeric pair =
      X(plus, minus, rest, zeta[0]) - X(plus, minus, rest, zeta[1]);
  require(!whole.is_zero() && !pair.is_zero() &&
              whole + pair == 7 / bar(q) - zeta[2],
          "E.3 outgoing cluster sum");
}
} // namespace

int main(int argc, char **argv) {
  require(argc == 4, "expected FeynCalc5, E100 plateau and split NMHV6");
  check_clusters();
  check_tree(argv[1], -8 * parke_taylor("3"), "-+-++", 14);
  check_tree(argv[2], parke_taylor("2"), "--+++", 11);
  check_tree(argv[3], split_six() / 2, "---+++", 44);
}
