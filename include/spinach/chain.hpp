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
/// Contiguous gamma insertions anticommute under simplify_spinor when
/// indices are out of canonical order.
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
/// Applies endpoint ordering and contiguous gamma ordering conventions.
///
/// @param expr Symbolic chain expression.
/// @return Canonically ordered chain expression.
GiNaC::ex canonicalize_spinor_chain(const GiNaC::ex &expr);

} // namespace spinach
