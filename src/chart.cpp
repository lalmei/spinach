#include "rewrite.hpp"

#include <spinach/expression.hpp>
#include <spinach/spinor.hpp>
#include <spinach/symbols.hpp>

#include <algorithm>
#include <array>
#include <optional>

namespace spinach::detail {
namespace {
using namespace GiNaC;
using Kind = SpinorSymbolKind;

// At six points a pair of bases and momentum conservation leave twelve
// free coordinates and two independent determinants. Keep both scales even
// for inhomogeneous inputs. Only pivots already inverted in the sum qualify.
struct Chart {
  Labels frame;
  exmap image;
  exvector atoms, variables, lift;

  Chart(const Labels &legs, const Labels &basis) : frame(basis) {
    const auto &p = frame[0], &q = frame[1], &r = frame[2], &s = frame[3];
    auto coordinate = [&](const ex &native) {
      variables.emplace_back(symbol("x" + std::to_string(variables.size())));
      lift.push_back(native);
      return variables.back();
    };
    const ex A = spa(p, q), B = spb(r, s);
    const auto a = coordinate(A), b = coordinate(B);
    using Row = std::array<ex, 2>;
    std::map<std::string, Row> x{{p, {1, 0}}, {q, {0, 1}}},
        y{{r, {1, 0}}, {s, {0, 1}}};
    auto bracket = [](ex (*make)(const std::string &, const std::string &),
                      const auto &i, const auto &j) -> ex {
      return i < j ? make(i, j) : -make(j, i);
    };
    // Write each spinor in its own basis by Cramer's rule. Solve
    // sum_i x_i y_i^T = 0 for the two remaining dotted rows.
    for (const auto &i : legs) {
      if (i == p || i == q)
        continue;
      x[i] = {coordinate(bracket(spa, i, q) / A),
              coordinate(bracket(spa, p, i) / A)};
      if (i != r && i != s)
        y[i] = {coordinate(bracket(spb, i, s) / B),
                coordinate(bracket(spb, r, i) / B)};
      for (int j : {0, 1}) {
        y[p][j] -= x[i][0] * y[i][j];
        y[q][j] -= x[i][1] * y[i][j];
      }
    }
    for (const auto &i : legs)
      for (const auto &j : legs)
        if (i < j) {
          image[spa(i, j)] =
              (a * (x[i][0] * x[j][1] - x[i][1] * x[j][0])).expand();
          image[spb(i, j)] =
              (b * (y[i][0] * y[j][1] - y[i][1] * y[j][0])).expand();
          for (const auto &atom : {spa(i, j), spb(i, j)})
            if (is_a<add>(image.at(atom)))
              atoms.push_back(atom);
        }
  }
};

std::size_t size(const ex &x) { return is_a<add>(x) ? x.nops() : 1; }

ex image(const ex &f, const Chart &chart) {
  return expand_terms(f.subs(chart.image, subs_options::no_pattern));
}

exvector summands(const ex &sum) {
  if (is_a<add>(sum))
    return {sum.begin(), sum.end()};
  return {sum};
}

ex product(const Powers &factors) {
  ex value = 1;
  for (const auto &[base, n] : factors)
    value *= pow(base, n);
  return value;
}

// Group by the complete vector of composite poles. Clear only the common
// Laurent denominator of each group before mapping onto the chart.
struct Group {
  Powers poles;
  exvector terms;
  std::vector<Powers> cleared;
};

struct Packet {
  Powers poles;
  std::map<ex, Group, ex_is_less> channels;
  explicit Packet(const ex &sum) {
    for (const auto &term : summands(sum)) {
      auto row = powers(term);
      ex channel = 1;
      for (const auto &[f, n] : row)
        if (n < 0 && is_a<add>(f))
          channel *= pow(f, -n);
      auto &g = channels[channel];
      g.terms.push_back(term);
      for (const auto &[f, n] : row)
        if (n < 0) {
          g.poles[f] = std::max(g.poles[f], -n);
          poles[f] = std::max(poles[f], -n);
        }
      g.cleared.push_back(std::move(row));
    }
    for (auto &[key, g] : channels)
      for (auto &row : g.cleared)
        for (const auto &[f, n] : g.poles)
          row[f] += n;
  }

  // Predict distributive work before allocating the expanded polynomials.
  std::size_t cost(const Chart &chart, std::size_t limit) const {
    std::size_t total = 0;
    for (const auto &[key, g] : channels)
      for (const auto &row : g.cleared) {
        std::size_t count = 1;
        for (const auto &[f, n] : row) {
          if (!n)
            continue;
          auto it = chart.image.find(f);
          if (it == chart.image.end())
            return limit;
          for (int k = 0; k < n; ++k) {
            count *= size(it->second);
            if (count >= limit)
              return limit;
          }
        }
        total += count;
        if (total >= limit)
          return limit;
      }
    return total;
  }

  ex numerator(const Chart &chart) const {
    exvector pieces;

    for (const auto &[key, g] : channels) {
      const auto local = product(g.poles);
      exvector terms;
      for (const auto &t : g.terms)
        terms.push_back(image(t * local, chart));
      // Bring the collected channel numerator to the global LCM.
      ex missing = 1;
      for (const auto &[f, k] : poles) {
        auto it = g.poles.find(f);
        int count = k - (it == g.poles.end() ? 0 : it->second);
        if (count)
          missing = expand_terms(missing * pow(image(f, chart), count));
      }
      pieces.push_back(expand_terms(add(terms) * missing));
    }
    return add(pieces);
  }
};

std::optional<Chart> choose(const Packet &packet, const Labels &legs) {
  std::optional<Chart> result;
  std::size_t best = 100001;
  for (const auto &p : legs)
    for (const auto &q : legs) {
      if (p >= q || !packet.poles.count(spa(p, q)))
        continue;
      for (const auto &r : legs)
        for (const auto &s : legs) {
          if (r >= s || r == p || r == q || s == p || s == q ||
              !packet.poles.count(spb(r, s)))
            continue;
          Chart trial(legs, {p, q, r, s});
          auto cost = packet.cost(trial, best);
          if (cost < best) {
            best = cost;
            result = std::move(trial);
          }
        }
    }
  return result;
}

bool supported(const ex &sum, const Labels &legs) {
  if (legs.size() != 6 || size(sum) > 2048)
    return false;
  for (auto it = sum.preorder_begin(); it != sum.preorder_end(); ++it) {
    if (is_a<symbol>(*it)) {
      auto s = parse_spinor_symbol(*it);
      if (!s || s->kind == Kind::Mandelstam || s->first >= s->second ||
          !std::binary_search(legs.begin(), legs.end(), s->first) ||
          !std::binary_search(legs.begin(), legs.end(), s->second))
        return false;
    }
    if (is_a<power>(*it) &&
        (std::abs(ex_to<numeric>(it->op(1)).to_int()) > 16 ||
         (!is_a<symbol>(it->op(0)) &&
          (!is_a<add>(it->op(0)) || !it->op(1).info(info_flags::negative) ||
           !it->op(0).info(info_flags::rational_polynomial)))))
      return false;
  }
  return true;
}

ex cancel_poles(ex n, Powers &poles, const Chart &chart) {
  std::map<std::pair<std::size_t, std::string>, ex> order;
  for (const auto &[f, k] : poles) {
    const auto d = image(f, chart);
    if (d.is_zero())
      throw std::domain_error("zero chart denominator");
    order.emplace(std::make_pair(size(d), encode_expression(f)), f);
  }
  for (const auto &[id, f] : order) {
    const auto d = image(f, chart);
    ex quotient;
    while (poles[f] && divide(n, d, quotient)) {
      n = quotient.expand();
      --poles[f];
    }
  }
  return n;
}

// Index GiNaC polynomial terms by exponent vectors in a fixed coordinate
// order. This avoids dependence on GiNaC's process-specific symbol order.
using Key = std::array<int, 14>;
using Terms = std::map<Key, ex>;

Terms coefficients(const ex &poly, const Chart &chart) {
  Terms result;
  for (const auto &term : summands(poly)) {
    Key key{};
    ex c = term;
    for (std::size_t i = 0; i < key.size(); ++i) {
      key[i] = term.degree(chart.variables[i]);
      if (key[i])
        c /= pow(chart.variables[i], key[i]);
    }
    result.emplace(key, c);
  }
  return result;
}

ex lift(const ex &n, const Chart &chart) {
  auto native = [&](const Key &k) {
    ex t = 1;
    for (std::size_t i = 0; i < k.size(); ++i)
      if (k[i])
        t *= pow(chart.lift[i], k[i]);
    return t;
  };
  Terms remaining = coefficients(n, chart);
  struct Pattern {
    ex brackets;
    Terms terms;
  };
  std::vector<Pattern> patterns;
  for (const auto &a : chart.atoms)
    patterns.push_back({a, coefficients(chart.image.at(a), chart)});
  for (std::size_t i = 0; i < chart.atoms.size(); ++i)
    for (std::size_t j = i; j < chart.atoms.size(); ++j) {
      const auto &a = chart.atoms[i], &b = chart.atoms[j];
      ex poly = (chart.image.at(a) * chart.image.at(b)).expand();
      if (is_a<add>(poly))
        patterns.push_back({a * b, coefficients(poly, chart)});
    }
  std::stable_sort(patterns.begin(), patterns.end(), [](auto &a, auto &b) {
    return a.terms.size() > b.terms.size();
  });

  // Try monomial translations of one or two bracket images. A matching
  // coefficient removes a residual term, a missing monomial costs one.
  // Extract one native term only when the net support drops by at least two.
  exvector result;
  std::vector<std::pair<Key, ex>> delta;
  while (!remaining.empty()) {
    int best = 1;
    ex selected;
    std::vector<std::pair<Key, ex>> subtraction;
    for (const auto &pattern : patterns) {
      if (int(pattern.terms.size()) <= best)
        break;
      const auto &[origin, scale] = *pattern.terms.begin();
      for (const auto &[key, value] : remaining) {
        Key offset;
        if (!std::equal(key.begin(), key.end(), origin.begin(),
                        std::greater_equal<int>()))
          continue;
        std::transform(key.begin(), key.end(), origin.begin(), offset.begin(),
                       std::minus<int>());
        ex c = value / scale;
        int gain = 0;
        delta.clear();
        for (const auto &[k, factor] : pattern.terms) {
          Key translated;
          std::transform(k.begin(), k.end(), offset.begin(), translated.begin(),
                         std::plus<int>());
          auto it = remaining.find(translated);
          auto coefficient = c * factor;
          if (it == remaining.end())
            --gain;
          else if (it->second.is_equal(coefficient))
            ++gain;
          delta.emplace_back(translated, coefficient);
        }
        if (gain > best) {
          best = gain;
          selected = c * pattern.brackets * native(offset);
          subtraction.swap(delta);
        }
      }
    }
    if (best == 1)
      break;
    result.push_back(selected);
    for (const auto &[key, c] : subtraction)
      if ((remaining[key] -= c).is_zero())
        remaining.erase(key);
  }
  for (const auto &[key, c] : remaining)
    result.push_back(c * native(key));
  return add(result);
}
} // namespace

ex reduce_chart(const ex &sum, const KinematicContext &context,
                RewriteStep &step) {
  if (size(sum) <= 32)
    return sum;
  for (const auto &legs : groups(context)) {
    if (!supported(sum, legs))
      continue;
    Packet packet(sum);
    if (packet.channels.size() < 2 || packet.channels.size() > 16 ||
        packet.poles.size() > 24)
      continue;
    auto chart = choose(packet, legs);
    if (!chart)
      continue;
    try {
      auto n = packet.numerator(*chart);
      if (size(n) > 4096)
        continue;
      n = cancel_poles(n, packet.poles, *chart);
      if (size(n) > 512)
        continue;
      auto lifted = (lift(n, *chart) / product(packet.poles)).expand();
      if (size(lifted) >= size(sum) || !supported(lifted, legs))
        continue;
      step = {"chart", {}, {}, {}, chart->frame, legs};
      // Replay clears one potentially larger denominator. Fall back to
      // local moves if this exceeds the distributive work limit.
      if (check_chart(sum, lifted, context, step))
        return lifted;
    } catch (const std::length_error &) {
      continue;
    }
  }
  return sum;
}

bool check_chart(const ex &sum, const ex &next, const KinematicContext &context,
                 const RewriteStep &step) {
  const auto &legs = step.conserved;
  if (!groups(context).count(legs) || !supported(sum, legs) ||
      !expand_terms(sum).is_equal(sum) || !supported(next, legs) ||
      !expand_terms(next).is_equal(next))
    return false;
  const Packet left(sum), right(next);
  if (left.poles.size() > 24 || left.channels.size() > 16)
    return false;
  const auto chart = choose(left, legs);
  if (!chart || chart->frame != step.labels)
    return false;
  // Check the proposed identity by clearing one common denominator of
  // the difference. This does not use the solver's channel numerators,
  // polynomial division, dictionary or chosen sequence of cancellations.
  Powers common = left.poles;
  for (const auto &[f, k] : right.poles) {
    if (!left.poles.count(f) && !left.poles.count(-f))
      return false;
    common[f] = std::max(common[f], k);
  }
  for (const auto &[f, k] : common)
    if (image(f, *chart).is_zero())
      return false;
  const auto denominator = product(common);
  std::size_t work = 0;
  std::map<ex, exvector, ex_is_less> blocks;
  for (const auto &term : summands(sum - next)) {
    const ex cleared = term * denominator;
    if (!cleared.info(info_flags::rational_polynomial))
      return false;
    // Delay distributing composite factors until after collection.
    ex composite = 1;
    for (const auto &[f, k] : powers(cleared))
      if (is_a<add>(f))
        composite *= pow(f, k);
    const auto row = image(cleared / composite, *chart);
    work += size(row);
    if (work > 100000)
      return false;
    blocks[composite].push_back(row);
  }
  exvector residual;
  for (const auto &[factor, terms] : blocks) {
    const ex d = image(factor, *chart);
    const auto block = expand_terms(d * add(terms));
    work += size(block);
    if (work > 100000)
      return false;
    residual.push_back(block);
  }
  return ex(add(residual)).is_zero();
}
} // namespace spinach::detail
