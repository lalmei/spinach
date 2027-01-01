#pragma once

#include <cstdint>
#include <functional>
#include <ginac/ginac.h>
#include <spinach/kinematics.hpp>
#include <string>
#include <vector>

namespace spinach {
/// @file search.hpp
/// @brief Opt-in exact simplification and checkable spinor identities.

/// @brief A rational expression on the common domain of its denominators.
/// Supply any denominators lost before construction (GiNaC eagerly cancels).
struct Amplitude {
  GiNaC::ex expression; ///< Rational function of massless brackets and sij.
  KinematicContext context{};       ///< Explicit all-outgoing massless sets.
  std::vector<GiNaC::ex> nonzero{}; ///< Extra nonzero conditions.
};

/// @brief Lexicographic cost, with Laurent term count first.
struct AmplitudeScore {
  std::size_t terms; ///< Expanded numerator terms, retaining composite poles.
  std::size_t nodes; ///< Tree size ignoring multiplicative unit signs.
};

/// @brief Count terms and tree nodes, including non-unit coefficients and
/// exponents.
/// @param expression Rational massless operator tree.
/// @return Expanded term count and size of the supplied tree.
AmplitudeScore amplitude_score(const GiNaC::ex &expression);

/// @brief One equation for replay, with full canonical state strings as IDs.
struct RewriteStep {
  std::string
      rule; ///< orient, expand, cancel, chart, factor, schouten or momentum.
  std::string before, after; ///< Exact states, in encode_expression format.
  std::string term; ///< Selected summand for local identities, otherwise empty.
  std::vector<std::string>
      labels; ///< Schouten operands, momentum i,r,j or chart p,q,r,s.
  std::vector<std::string> conserved; ///< Sorted set for momentum or chart.
};

/// @brief Domain and ordered equations. Verification needs the trusted input.
struct Derivation {
  std::string source, endpoint; ///< Canonical IDs even for a zero-step path.
  std::vector<std::string> nonzero; ///< Canonical guards for the whole path.
  std::vector<RewriteStep> steps;   ///< Ordered equations.
};

/// @brief Optional ranking signal. Higher scores get explored earlier.
/// The policy receives read-only state data and cannot supply a rewrite.
using MovePolicy =
    std::function<int(const GiNaC::ex &, const RewriteStep &, AmplitudeScore)>;

/// @brief Limits count local identities. Preparation (including the
/// bounded six-point chart pass) and final factoring are
/// fixed passes.
struct SearchOptions {
  bool explore = false;              ///< Allow non-improving moves.
  std::size_t max_candidates = 2000; ///< Total attempted local transformations.
  std::size_t max_depth = 16; ///< Maximum number of local identities per path.
  std::size_t max_growth = 2; ///< Extra terms above the starting count.
  std::uint32_t seed = 0;     ///< Reproducible tie-breaking in exploration.
  MovePolicy policy{};        ///< Optional advisory priority.
};

/// @brief Best verified result under the requested limits.
struct SearchResult {
  GiNaC::ex expression;    ///< Selected output.
  Derivation proof;        ///< Machine-readable equations and domain.
  std::string termination; ///< Stopping condition, never an optimality claim.
  std::size_t candidates = 0; ///< Attempted local transformations.
  std::size_t states = 0; ///< Distinct local states admitted, including root.
};

/// @brief Run deterministic greedy reduction or bounded exploration, then
/// verify.
/// @param input Trusted source, momentum declarations and extra guards.
/// @param options Candidate limits, traversal mode and ranking policy.
/// @return The selected expression, proof and termination diagnostics.
SearchResult simplify_amplitude(const Amplitude &input,
                                const SearchOptions &options = {});

/// @brief Replay against a trusted source and claimed output, without search or
/// policy.
/// @param input Trusted original amplitude, including domain assumptions.
/// @param output Claimed final expression.
/// @param proof State chain and identities to check.
/// @return True if all equations hold on the declared common domain.
bool verify_derivation(const Amplitude &input, const GiNaC::ex &output,
                       const Derivation &proof);
} // namespace spinach
