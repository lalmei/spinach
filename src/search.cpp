#include "rewrite.hpp"
#include <spinach/expression.hpp>
#include <spinach/spinor.hpp>
#include <spinach/symbols.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <random>
#include <tuple>
#include <unordered_map>

namespace spinach {
namespace {
using namespace GiNaC;
using detail::Labels;
using Kind = SpinorSymbolKind;

std::size_t nodes(const ex &x) {
  // GiNaC can move a minus sign across a composite pole. Count modulo
  // unit signs so the priority is independent of symbol allocation order.
  std::size_t count = 0, children = 0;
  for (const auto &child : x) {
    if (is_a<mul>(x) && child.is_equal(-1))
      continue;
    ++children;
    count += nodes(child);
  }
  return count + (children != 1);
}

std::size_t term_count(const ex &expanded) {
  return is_a<add>(expanded) ? expanded.nops()
                             : std::size_t(!expanded.is_zero());
}

// A local identity changes only a handful of summands. Reuse the unchanged
// tree sizes for large states, without relying on the hash for equality.
struct TreeSizes {
  std::unordered_map<ex, std::size_t> sizes;
  std::size_t operator()(const ex &x) {
    if (!is_a<add>(x) || x.nops() <= 32)
      return nodes(x);
    std::size_t size = 1;
    for (const auto &term : x) {
      auto it = sizes.try_emplace(term, 0);
      if (it.second)
        it.first->second = nodes(term);
      size += it.first->second;
    }
    return size;
  }
};

bool better(AmplitudeScore a, AmplitudeScore b) {
  return std::tie(a.terms, a.nodes) < std::tie(b.terms, b.nodes);
}

// Compare Laurent exponents structurally, without dividing by a summand.
// A positive difference means the bracket occurs in T or is a pole of U.
// Extracting it from T therefore needs no additional nonzero assumption.
using Pair = std::pair<std::string, std::string>;
using Pairs = std::map<Pair, std::pair<SpinorSymbol, SpinorSymbol>>;
void pairs(detail::Powers diff, const detail::Powers *other, Pairs &result) {
  if (other)
    for (const auto &[base, n] : *other)
      diff[base] -= n;
  std::map<std::string, SpinorSymbol> brackets;
  std::size_t inverse = 0;
  for (const auto &[atom, n] : diff) {
    if (!n)
      continue;
    if (other && ((n != 1 && n != -1) || !is_a<symbol>(atom)))
      return;
    if (n < 0) {
      ++inverse;
      continue;
    }
    if (auto s = parse_spinor_symbol(atom); s && s->kind != Kind::Mandelstam)
      brackets.emplace(encode_expression(atom), *s);
    else if (other)
      return;
  }
  if (other && (brackets.size() != 2 || inverse != 2))
    return;
  for (auto l = brackets.begin(); l != brackets.end(); ++l)
    for (auto r = std::next(l); r != brackets.end(); ++r)
      result.emplace(Pair{l->first, r->first},
                     std::make_pair(l->second, r->second));
}

template <typename Visit>
void moves(const ex &state, const KinematicContext &context, Visit visit) {
  std::map<std::string, ex> terms;
  if (is_a<add>(state)) {
    for (const auto &t : state)
      terms.emplace(encode_expression(t), t);
  } else {
    terms.emplace(encode_expression(state), state);
  }

  const auto sets = detail::groups(context);
  for (const auto &[id, term] : terms) {
    Pairs candidates;
    const auto factors = detail::powers(term);
    pairs(factors, nullptr, candidates);
    // Bound the quadratic common-denominator pass to small sums.
    if (terms.size() <= 32)
      for (const auto &other : terms)
        if (id != other.first) {
          const auto other_factors = detail::powers(other.second);
          pairs(factors, &other_factors, candidates);
        }
    for (const auto &entry : candidates) {
      const auto &a = entry.second.first, &b = entry.second.second;
      if (a.kind == b.kind) {
        const auto &i = a.first, &j = a.second, &k = b.first, &l = b.second;
        if (std::set<std::string>{i, j, k, l}.size() != 4)
          continue;
        const auto bracket = [&](const auto &p, const auto &q) {
          return make_spinor_symbol(a.kind, p, q);
        };
        const auto replacement = detail::orient(
            bracket(i, k) * bracket(j, l) - bracket(i, l) * bracket(j, k),
            context);
        const auto next = term / (bracket(i, j) * bracket(k, l)) * replacement;
        if (!visit(
                term, next,
                RewriteStep{"schouten",
                            {},
                            {},
                            id,
                            {a.kind == Kind::Angle ? "spa" : "spb", i, j, k, l},
                            {}}))
          return;
      } else {
        // "spa" sorts before "spb" in the canonical codec.
        for (const auto &r : {a.first, a.second}) {
          if (b.first != r && b.second != r)
            continue;
          const auto &i = a.first == r ? a.second : a.first;
          const auto &j = b.first == r ? b.second : b.first;
          if (!context.is_massless(i) || !context.is_massless(j))
            continue;
          for (const auto &set : sets) {
            if (!std::binary_search(set.begin(), set.end(), r))
              continue;
            ex replacement = 0;
            for (const auto &p : set)
              if (p != r && p != i && p != j)
                replacement -= spa(i, p) * spb(p, j);
            const auto next = term /
                              detail::orient(spa(i, r) * spb(r, j), context) *
                              detail::orient(replacement, context);
            if (!visit(term, next,
                       RewriteStep{"momentum", {}, {}, id, {i, r, j}, set}))
              return;
          }
        }
      }
    }
  }
}

struct Node {
  ex value;
  AmplitudeScore score;
  std::size_t depth;
  std::shared_ptr<Node> parent;
  RewriteStep move;
};
using Ptr = std::shared_ptr<Node>;

void append(Derivation &proof, RewriteStep move, const ex &next) {
  move.before = proof.endpoint;
  proof.endpoint = move.after = encode_expression(next);
  proof.steps.push_back(std::move(move));
}
} // namespace

AmplitudeScore amplitude_score(const GiNaC::ex &expression) {
  encode_expression(expression);
  return {term_count(detail::expand_terms(expression)), nodes(expression)};
}

SearchResult simplify_amplitude(const Amplitude &input,
                                const SearchOptions &options) {
  SearchResult result;
  auto &proof = result.proof;
  proof.source = proof.endpoint = encode_expression(input.expression);
  proof.nonzero = detail::domain(input);
  auto current = input.expression;
  auto prepare = [&](std::string rule, const ex &next) {
    if (!next.is_equal(current)) {
      append(proof, {std::move(rule), {}, {}, {}, {}, {}}, next);
      current = next;
    }
  };
  prepare("orient", detail::orient(current, input.context));
  const auto cancelled = detail::cancel(current);
  if (!cancelled.is_equal(current) &&
      better(amplitude_score(cancelled), amplitude_score(current)))
    prepare("cancel", cancelled);
  const auto original = current;
  const auto prefix = proof.steps.size();
  prepare("expand", detail::expand_terms(current));

  const auto initial_terms = term_count(current);
  RewriteStep chart;
  const auto reduced = detail::reduce_chart(current, input.context, chart);
  if (term_count(reduced) < initial_terms) {
    append(proof, std::move(chart), reduced);
    current = reduced;
  }

  std::mt19937 rng(options.seed);
  // Use a bounded best-first frontier. Retaining a small set of alternatives
  // prevents a large six-point state from dominating memory.
  using Key = std::tuple<long long, std::size_t, std::size_t, std::uint32_t,
                         std::size_t>;
  std::map<Key, Ptr> frontier;
  TreeSizes sizes;
  auto best = std::make_shared<Node>(
      Node{current, {term_count(current), sizes(current)}, 0, {}, {}});
  const auto start = best->score.terms;
  frontier.emplace(Key{}, best);
  exset seen{0};
  result.states = 1;
  bool depth_limit = false, pruned = false;
  while (!frontier.empty() && best->score.terms > 1 &&
         result.candidates < options.max_candidates) {
    auto parent = frontier.begin()->second;
    frontier.erase(frontier.begin());
    if (parent->depth == options.max_depth) {
      depth_limit = true;
      continue;
    }
    moves(parent->value, input.context,
          [&](const ex &term, const ex &replacement, RewriteStep move) {
            ++result.candidates;
            const bool more = result.candidates < options.max_candidates;
            const ex next = parent->value + (replacement - term).expand();
            AmplitudeScore score{term_count(next), 0};
            if (score.terms > start &&
                score.terms - start > options.max_growth) {
              pruned = true;
              return more;
            }
            if (!options.explore && score.terms >= parent->score.terms)
              return more;
            if (!seen.insert(next - current).second)
              return more;
            score.nodes = sizes(next);
            ++result.states;
            int priority = 0;
            if (options.explore && options.policy) {
              move.before = encode_expression(parent->value);
              move.after = encode_expression(next);
              priority = options.policy(parent->value, move, score);
            }
            auto child = std::make_shared<Node>(
                Node{next, score, parent->depth + 1, parent, std::move(move)});
            if (better(score, best->score))
              best = child;
            frontier.emplace(Key{-static_cast<long long>(priority), score.terms,
                                 score.nodes, options.explore ? rng() : 0,
                                 result.states},
                             child);
            if (frontier.size() > (options.explore ? 32u : 1u)) {
              frontier.erase(std::prev(frontier.end()));
              pruned = true;
            }
            return more && best->score.terms > 1;
          });
  }
  if (best->score.terms <= 1)
    result.termination = "term_target";
  else if (result.candidates >= options.max_candidates)
    result.termination = "candidate_limit";
  else if (depth_limit)
    result.termination = "depth_limit";
  else if (!options.explore)
    result.termination = "greedy_stop";
  else
    result.termination = pruned ? "frontier_pruned" : "frontier_empty";

  std::vector<Ptr> path;
  for (auto p = best; p->parent; p = p->parent)
    path.push_back(p);
  for (auto it = path.rbegin(); it != path.rend(); ++it)
    append(proof, (*it)->move, (*it)->value);
  current = best->value;
  const auto factored = detail::factor_common(current);
  if (nodes(factored) < nodes(current))
    prepare("factor", factored);
  if (best->score.terms == initial_terms && nodes(original) <= nodes(current)) {
    proof.steps.resize(prefix);
    proof.endpoint = encode_expression(original);
    current = original;
  }
  result.expression = current;
  if (!verify_derivation(input, current, proof))
    throw std::logic_error("exact replay failed");
  return result;
}
} // namespace spinach
