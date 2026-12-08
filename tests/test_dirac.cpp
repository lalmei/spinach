#include <spinach/dirac.hpp>
#include <spinach/tensor.hpp>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
void require_equal(const GiNaC::ex &actual, const GiNaC::ex &expected) {
  if (!(actual - expected).expand().is_zero()) {
    std::cerr << "expected: " << expected << "\nactual:   " << actual << '\n';
    std::abort();
  }
}
template <class Operation> void require_invalid(Operation operation) {
  try {
    operation();
  } catch (const std::invalid_argument &) {
    return;
  }
  std::cerr << "expected std::invalid_argument\n";
  std::abort();
}
} // namespace

int main() {
  using namespace spinach;
  const GiNaC::symbol D("D"), eps("eps"), m("m");
  const GammaFactor mu{DiracKind::Index, "mu"}, nu{DiracKind::Index, "nu"};
  const GammaFactor rho{DiracKind::Index, "rho"};
  const GammaFactor l{DiracKind::Slash, "l"}, q{DiracKind::Slash, "q"};
  const GammaFactor five{DiracKind::Gamma5, ""};
  const auto trace = [&](std::vector<GammaFactor> word) {
    return reduce_dirac_trace(word, D);
  };
  const auto l2 = dot("l", "l");
  const auto lq = dot("l", "q");
  const auto g = metric("mu", "nu");
  require_equal(trace({}), 4);
  require_equal(trace({l, mu, q}), 0);
  require_equal(trace({mu, mu}), 4 * D);
  require_equal(trace({mu, l, mu, q}), 4 * (2 - D) * lq);
  require_equal(reduce_dirac_trace({mu, l, mu, q}, 2 - 2 * eps), 8 * eps * lq);
  require_equal(trace({mu, nu, mu, nu}), 4 * D * (2 - D));
  // The contracted pair straddles three insertions and one more at the seam.
  const GammaFactor r{DiracKind::Slash, "r"}, s{DiracKind::Slash, "s"};
  require_equal(trace({mu, l, q, r, mu, s}),
                4 * (2 - D) *
                    (lq * dot("r", "s") - dot("l", "r") * dot("q", "s") +
                     dot("l", "s") * dot("q", "r")));
  // Equal end slashes and either orientation of a dummy sandwich at the
  // trace boundary reduce without branching over the middle generators.
  const auto four_slashes = trace({l, q, r, s});
  require_equal(trace({q, l, q, r, s, q}), dot("q", "q") * four_slashes);
  require_equal(trace({l, mu, q, r, s, mu}), (2 - D) * four_slashes);
  // Both summed indices survive the initial scan. Pairing the leading gamma
  // with different partners must restore the other dummy and its position.
  require_equal(trace({mu, nu, l, q, mu, nu, r, s}),
                4 * D * (2 - D) * lq * dot("r", "s") +
                    4 * (D * D - 10 * D + 16) *
                        (dot("l", "r") * dot("q", "s") -
                         dot("l", "s") * dot("q", "r")));
  // Equal spellings in different index spaces do not create dummy indices.
  const GammaFactor slash_mu{DiracKind::Slash, "mu"};
  require_equal(trace({mu, slash_mu}), 4 * indexed_momentum("mu", "mu"));
  require_equal(trace({mu, nu, rho, nu, mu, q}),
                4 * (2 - D) * (2 - D) * indexed_momentum("q", "rho"));
  require_equal(trace({l, l, l, l, l, l, l, l, l, l, l, l}),
                4 * GiNaC::pow(l2, 6));

  // Three copies of l² fill the packed count. One of the remaining pairings
  // contributes a fourth; its siblings must recover the original count.
  require_equal(trace({l, l, l, l, l, l, l, q, l, q}),
                4 * GiNaC::pow(l2, 3) * (2 * lq * lq - l2 * dot("q", "q")));

  // Pair the first of ten distinct slashes explicitly. Each remaining
  // eight-slash trace uses the ordinary product constructor.
  std::vector<GammaFactor> distinct;
  for (const char *name : {"a", "b", "z", "s", "t", "q", "r", "d", "k", "p"})
    distinct.push_back({DiracKind::Slash, name});
  const GiNaC::numeric signed_weight(-3, 7);
  GiNaC::ex paired_sum = 0;
  for (std::size_t i = 1; i < distinct.size(); ++i) {
    std::vector<GammaFactor> rest(distinct.begin() + 1, distinct.end());
    rest.erase(rest.begin() + (i - 1));
    const auto pair = dot(distinct.front().label, distinct[i].label);
    paired_sum += (i % 2 ? 1 : -1) * signed_weight * pair * trace(rest);
  }
  const auto ten_trace = reduce_dirac_sum({{signed_weight, distinct}}, D);
  if (!ten_trace.is_equal(paired_sum.expand()))
    throw std::runtime_error("distinct-slash sum has unexpected GiNaC structure");
  // A cyclic rotation enumerates these 945 products in a different order.
  // Both sums must give the same canonical GiNaC expression and hash.
  std::rotate(distinct.begin(), distinct.begin() + 1, distinct.end());
  const auto rotated_trace = reduce_dirac_sum({{signed_weight, distinct}}, D);
  if (!rotated_trace.is_equal(ten_trace) ||
      rotated_trace.gethash() != ten_trace.gethash())
    throw std::runtime_error("rotating a distinct-slash trace changed its sum");

  // Distinct input words can produce the same tensor monomial. Preserve a
  // small exact residual after combining large weights across their traces.
  const auto large = GiNaC::pow(GiNaC::numeric(2), 100);
  const auto third = GiNaC::numeric(1, 3);
  require_equal(
      reduce_dirac_sum({{large * m, {l, q}}, {(third - large) * m, {q, l}}}, D),
      4 * third * m * lq);
  // Two differently ordered traces contribute to the same scalar. Each
  // contribution fits in a long, while their positive/negative sum does not.
  const GiNaC::numeric boundary(std::numeric_limits<long>::max() / 4);
  for (int sign : {-1, 1}) {
    const auto weight = sign * boundary;
    require_equal(reduce_dirac_sum({{weight, {l, q}}, {weight, {q, l}}}, D),
                  8 * weight * lq);
  }
  require_equal(reduce_dirac_sum({{boundary, {l, q}},
                                  {boundary, {q, l}},
                                  {third - 2 * boundary, {five, five, l, q}}},
                                 D),
                4 * third * lq);
  // Exercise both orders of mixed integer/rational accumulation.
  for (const auto &weight : {GiNaC::ex(1), GiNaC::ex(third)}) {
    require_equal(
        reduce_dirac_sum({{weight, {l, q}}, {1 + third - weight, {q, l}}}, D),
        4 * (1 + third) * lq);
  }
  // The outside coefficient and the index dimension may both expand and
  // combine with a generated tensor factor when materialized.
  require_equal(
      reduce_dirac_sum({{(m + lq) * lq, {mu, mu, l, q}}}, 2 - 2 * eps),
      4 * (2 - 2 * eps) * (m + lq) * lq * lq);

  // Finished symbol products must support structural comparison and ordinary
  // GiNaC operations. A derived symbol takes the general evaluation path.
  const GiNaC::realsymbol real_weight("w");
  for (const auto &weight : {GiNaC::ex(m), GiNaC::ex(real_weight)}) {
    const auto product = reduce_dirac_sum({{weight, {l, l, l, l, q, q}}}, D);
    const auto expected = 4 * weight * GiNaC::pow(l2, 2) * dot("q", "q");
    if (!product.is_equal(expected))
      throw std::runtime_error("unexpected GiNaC product structure");
    require_equal(product.subs(l2 == weight + 1),
                  expected.subs(l2 == weight + 1));
  }

  // Distinct scalar products can expand to the same tensor monomial.
  require_equal(reduce_dirac_sum({{(m + lq) * third, {mu, mu, l, q}},
                                  {-third * lq * D, {q, l}}}, D),
                4 * third * m * D * lq);
  // Keep non-polynomial dimensions and large powers in the GiNaC path.
  const auto dimension = GiNaC::sin(eps) + 1 / (1 + m);
  require_equal(reduce_dirac_sum({{GiNaC::pow(lq, 40), {mu, l, mu, q}}},
                                 dimension),
                4 * (2 - dimension) * GiNaC::pow(lq, 41));

  // Final expansion negates LONG_MIN and combines its symbol term with
  // another weight. Both intermediate coefficients exceed native range.
  const GiNaC::numeric min_long(std::numeric_limits<long>::min());
  require_equal(reduce_dirac_sum({{(min_long / 4) * (m - 1), {l, q}},
                                  {(min_long / 4) * m, {q, l}}},
                                 D),
                min_long * (2 * m - 1) * lq);
  // The fourth copy of a factor lives in overflow. Expansion adds more
  // copies of that same factor while preserving a second symbol.
  require_equal(
      reduce_dirac_sum(
          {{GiNaC::pow(l2, 3) + m, {l, l, l, l, l, l, l, l, q, q}}}, D),
      4 * (GiNaC::pow(l2, 7) + m * GiNaC::pow(l2, 4)) * dot("q", "q"));

  // These short names share a lookup slot. Keep the full byte sequence
  // and the generator kind distinct when the slot is replaced repeatedly.
  const std::vector<std::string> colliding{"a", "!", std::string("a\0", 2),
                                           "long_generator"};
  std::vector<WeightedTrace> collision_words;
  GiNaC::ex collision_expected = 0;
  for (const auto &name : colliding) {
    const GammaFactor k{DiracKind::Slash, name}, i{DiracKind::Index, name};
    collision_words.push_back({1, {k, k}});
    collision_words.push_back({2, {i, k}});
    collision_expected +=
        4 * dot(name, name) + 8 * indexed_momentum(name, name);
  }
  require_equal(reduce_dirac_sum(std::move(collision_words), D),
                collision_expected);

  // Grow one batch past the direct-lookup prefix. Each off-shell momentum
  // pairs with two different generators, in both orders across words.
  std::vector<WeightedTrace> many_labels;
  GiNaC::ex many_labels_expected = 0;
  for (int i = 0; i < 80; ++i) {
    const auto label = "z" + std::to_string(i);
    const GammaFactor z{DiracKind::Slash, label};
    many_labels.push_back({2, {l, z}});
    many_labels.push_back({-1, {z, l}});
    many_labels.push_back({1, {q, z}});
    many_labels_expected += 4 * (dot("l", label) + dot("q", label));
  }
  require_equal(reduce_dirac_sum(std::move(many_labels), D),
                many_labels_expected);

  // Reusing a scalar coefficient must preserve the gamma5 crossing sign
  // and reset the dummy count for each word. More than 128 distinct weights
  // exercise cache turnover within one batch.
  std::vector<WeightedTrace> signed_words;
  GiNaC::ex signed_expected = 0;
  for (int i = 1; i <= 150; ++i) {
    const auto label = "w" + std::to_string(i);
    const GammaFactor k{DiracKind::Slash, label};
    const auto weight = (m + i) * third;
    signed_words.push_back({weight, {mu, mu, k, q}});
    signed_words.push_back({weight, {five, k, five, q}});
    signed_expected += 4 * weight * (D - 1) * dot("q", label);
  }
  require_equal(reduce_dirac_sum(std::move(signed_words), D), signed_expected);

  // Expand tr[gamma_mu (l/ + m) gamma_nu (l/ + q/ + m)] by linearity.
  const auto momentum_tensor =
      4 * (2 * indexed_momentum("l", "mu") * indexed_momentum("l", "nu") +
           indexed_momentum("l", "mu") * indexed_momentum("q", "nu") +
           indexed_momentum("q", "mu") * indexed_momentum("l", "nu") -
           g * (l2 + lq));
  const auto vector =
      trace({mu, l, nu, l}) + trace({mu, l, nu, q}) +
      m * (trace({mu, l, nu}) + trace({mu, nu, l}) + trace({mu, nu, q})) +
      m * m * trace({mu, nu});
  require_equal(vector, momentum_tensor + 4 * m * m * g);
  const auto axial =
      trace({mu, five, l, nu, five, l}) + trace({mu, five, l, nu, five, q}) +
      m * (trace({mu, five, l, nu, five}) + trace({mu, five, nu, five, l}) +
           trace({mu, five, nu, five, q})) +
      m * m * trace({mu, five, nu, five});
  require_equal(axial, momentum_tensor - 4 * m * m * g);
  require_equal(trace({five, five, five, five}), 4);
  // The HV frame is orthonormal with signature (+---) and fixed orientation.
  const std::array<std::string, 4> frame{"e0", "e1", "e2", "e3"};
  const GammaFactor e0{DiracKind::Slash, "e0"}, e1{DiracKind::Slash, "e1"};
  const GammaFactor e2{DiracKind::Slash, "e2"}, e3{DiracKind::Slash, "e3"};
  const auto hv = [&](std::vector<GammaFactor> word) {
    return reduce_dirac_trace_hv(word, D, frame);
  };
  require_equal(hv({five, e0, e1, e2, e3}), -4 * GiNaC::I);
  require_equal(hv({five, e1, e0, e2, e3}), 4 * GiNaC::I);
  require_equal(hv({five, five}), 4);
  require_equal(hv({mu, five, mu, five}), 4 * (D - 8));
  require_equal(trace({mu, five, mu, five}), -4 * D);

  // Only literally identical words in a common prescription may share a trace.
  const std::vector<WeightedTrace> axial_sum{{m, {mu, five, mu, five}},
                                             {1, {mu, five, mu, five}}};
  require_equal(reduce_dirac_sum(axial_sum, D), -4 * D * (m + 1));
  require_equal(reduce_dirac_sum(axial_sum, D, frame), 4 * (D - 8) * (m + 1));
  require_equal(reduce_dirac_sum({{1, {mu, l}}, {-1, {slash_mu, l}}}, D),
                trace({mu, l}) - trace({slash_mu, l}));
  require_equal(
      reduce_dirac_sum({{1, {mu, l, q, nu}}, {-1, {mu, q, l, nu}}}, D),
      trace({mu, l, q, nu}) - trace({mu, q, l, nu}));
  require_equal(reduce_dirac_sum({{m, {l, q}}, {-m, {l, q}}}, D), 0);
  require_equal(reduce_dirac_sum({}, D), 0);
  require_invalid([&] {
    reduce_dirac_sum({}, D, std::array<std::string, 4>{"e0", "e1", "e1", "e3"});
  });
  require_invalid([&] { reduce_dirac_sum({{1, {five}}, {-1, {five}}}, D); });
  require_invalid([&] { reduce_dirac_sum({{0, {mu, mu, mu}}}, D, frame); });

  require_invalid([&] { trace({five, mu, nu, l, q}); });
  require_invalid([&] { trace({mu, nu, mu, mu}); });
  require_invalid([&] { trace({{DiracKind::Gamma5, "mu"}, five}); });
  require_invalid([&] {
    reduce_dirac_trace_hv({five, five}, D, {"e0", "e1", "e1", "e3"});
  });
}
