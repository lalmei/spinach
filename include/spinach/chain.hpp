#pragma once

#include <ginac/ginac.h>

#include <optional>
#include <string>
#include <vector>

namespace spinach {

/// @file chain.hpp
/// @brief Structured spinor chains with slash and gamma insertions.

/// @brief Kind of middle segment in a SpinorChain.
enum class ChainSegmentKind {
  Slash, ///< Momentum slash insertion, e.g. @c P in @c chain(i|P|j).
  Gamma, ///< Gamma matrix insertion with a Lorentz index label.
};

/// @brief One middle segment of a structured spinor chain.
struct ChainSegment {
  ChainSegmentKind kind; ///< Segment type.
  std::string label;     ///< Momentum or gamma index label.
};

/// @brief Structured representation of a spinor chain.
///
/// Endpoint labels are stored in @ref left and @ref right. Middle insertions
/// appear in order in @ref segments.
struct SpinorChain {
  std::string left;                  ///< Left endpoint label.
  std::string right;                 ///< Right endpoint label.
  std::vector<ChainSegment> segments; ///< Ordered middle insertions.
};

/// @brief Bracket at the left endpoint of a massless spinor chain.
enum class ChainChirality {
  Angle,  ///< Start with an angle bracket.
  Square, ///< Start with a square bracket.
};

/// @brief Build an empty middle spinor chain @c chain(left|right).
///
/// @param left Left endpoint label.
/// @param right Right endpoint label.
/// @return Symbolic chain expression.
GiNaC::ex chain(const std::string &left, const std::string &right);

/// @brief Build a chain with one slash insertion: @c chain(left|P|right).
///
/// @param left Left endpoint label.
/// @param momentum Slash momentum label.
/// @param right Right endpoint label.
/// @return Symbolic chain expression.
GiNaC::ex chain_slash(const std::string &left, const std::string &momentum,
                      const std::string &right);

/// @brief Build a chain with gamma insertions between the endpoints.
///
/// The segment order is significant and is preserved by simplify_spinor.
///
/// @param left Left endpoint label.
/// @param gamma_indices Lorentz index labels in chain order.
/// @param right Right endpoint label.
/// @return Symbolic chain expression.
GiNaC::ex chain_gamma(const std::string &left,
                      const std::vector<std::string> &gamma_indices,
                      const std::string &right);

/// @brief Encode a SpinorChain as a symbolic GiNaC expression.
///
/// @param chain Structured chain to encode.
/// @return Symbolic chain expression.
GiNaC::ex make_spinor_chain(const SpinorChain &chain);

/// @brief Parse a symbolic chain expression into SpinorChain.
///
/// Recognizes both structured encodings and legacy pipe-separated names.
///
/// @param expr Symbolic expression to parse.
/// @return Parsed chain, or @c std::nullopt if @p expr is not a chain.
std::optional<SpinorChain> parse_spinor_chain(const GiNaC::ex &expr);

/// @brief Canonicalize a chain expression without full simplification.
///
/// Orders endpoints only on chains without insertions. A repeated endpoint
/// then gives zero. Chains with insertions retain their orientation and order.
///
/// @param expr Symbolic chain expression.
/// @return Canonically ordered chain expression.
GiNaC::ex canonicalize_spinor_chain(const GiNaC::ex &expr);

/// @brief Factor an ordered massless slash chain into alternating brackets.
///
/// Calling this function asserts that both endpoints and every slash label
/// represent individual null momenta in four dimensions. For an angle start,
/// @c chain_slash("i","p","j") gives @c spa("i","p") times @c spb("p","j").
/// Each additional insertion switches the bracket type again.
///
/// @param expr A single chain as returned by the chain constructors.
/// @param left Bracket type at the left endpoint.
/// @return Bracket product in input order, or zero for equal adjacent labels.
/// @throws std::invalid_argument for non-chains, empty labels, or gamma
/// insertions.
GiNaC::ex expand_massless_chain(const GiNaC::ex &expr, ChainChirality left);

/// @brief Evaluate a four-dimensional Dirac trace of massless momentum slashes.
///
/// An even trace is the sum of its two cyclic alternating bracket products.
/// An odd trace vanishes and the trace of the identity is four.
///
/// @param momenta Ordered labels of individual null momenta.
/// @return The trace with no chiral projector or normalization factor.
/// @throws std::invalid_argument for an empty momentum label.
GiNaC::ex trace_massless_slashes(const std::vector<std::string> &momenta);

} // namespace spinach
