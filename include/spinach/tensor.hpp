#pragma once

#include <ginac/ginac.h>

#include <optional>
#include <string>

namespace spinach {

/// @file tensor.hpp
/// @brief Lorentz tensor building blocks.

/// @brief Kind of operand accepted by a Lorentz dot product.
enum class LorentzOperandKind {
  Momentum,     ///< Momentum label with an implicit contracted Lorentz index.
  MassiveVector ///< Massive vector polarization with an explicit Lorentz index.
};

/// @brief Parsed operand of a Lorentz dot product.
///
/// Momentum operands use only @c momentum. Massive vector operands use all
/// fields and correspond to @c epsv(momentum, first_little_group,
/// second_little_group, lorentz_index).
struct LorentzOperand {
  LorentzOperandKind kind;         ///< Operand category.
  std::string momentum;            ///< Momentum or particle label.
  std::string first_little_group;  ///< First little-group index for epsv.
  std::string second_little_group; ///< Second little-group index for epsv.
  std::string lorentz_index;       ///< Lorentz index label for epsv.
};

/// @brief Parsed Lorentz dot product metadata.
struct LorentzDot {
  LorentzOperand left;  ///< Left dot-product operand.
  LorentzOperand right; ///< Right dot-product operand.
};

/// @brief Parsed Lorentz metric metadata.
struct MetricTensor {
  std::string first;  ///< First Lorentz index label.
  std::string second; ///< Second Lorentz index label.
};

/// @brief Build a momentum operand for lower-level dot construction.
///
/// Most user code can call @c dot("p", "q") directly.
///
/// @param label Momentum label.
/// @return Parsed-style momentum operand.
LorentzOperand momentum_operand(const std::string &label);

/// @brief Build a Lorentz dot product between two momentum labels.
///
/// The simplifier treats @c dot(a,b) as symmetric but does not apply mass-shell
/// assumptions, so @c dot("p","p") remains symbolic.
///
/// @param first First momentum label.
/// @param second Second momentum label.
/// @return Symbolic Lorentz dot product.
GiNaC::ex dot(const std::string &first, const std::string &second);

/// @brief Build a Lorentz dot product from parsed operands.
///
/// @param first First operand.
/// @param second Second operand.
/// @return Symbolic Lorentz dot product.
GiNaC::ex dot(const LorentzOperand &first, const LorentzOperand &second);

/// @brief Build a Lorentz dot product between a momentum and vector expression.
///
/// The vector expression must currently be a supported Spinach vector object
/// such as @c epsv(...).
///
/// @param momentum Momentum label.
/// @param vector Vector expression.
/// @return Symbolic Lorentz dot product.
GiNaC::ex dot(const std::string &momentum, const GiNaC::ex &vector);

/// @brief Build a Lorentz dot product between a vector expression and momentum.
///
/// The vector expression must currently be a supported Spinach vector object
/// such as @c epsv(...).
///
/// @param vector Vector expression.
/// @param momentum Momentum label.
/// @return Symbolic Lorentz dot product.
GiNaC::ex dot(const GiNaC::ex &vector, const std::string &momentum);

/// @brief Build a Lorentz dot product between two vector expressions.
///
/// Both expressions must currently be supported Spinach vector objects such as
/// @c epsv(...).
///
/// @param first First vector expression.
/// @param second Second vector expression.
/// @return Symbolic Lorentz dot product.
GiNaC::ex dot(const GiNaC::ex &first, const GiNaC::ex &second);

/// @brief Build a Lorentz metric tensor \f$g^{\mu\nu}\f$.
///
/// The simplifier treats the two indices symmetrically. It also applies narrow,
/// product-level contractions into supported explicit vector operands such as
/// @c epsv(...,nu) when the contracted index is unambiguous. Diagonal entries
/// such as @c metric("mu","mu") remain symbolic.
///
/// @param first First Lorentz index label.
/// @param second Second Lorentz index label.
/// @return Symbolic Lorentz metric tensor.
GiNaC::ex metric(const std::string &first, const std::string &second);

/// @brief Parse a Lorentz dot product expression.
///
/// @param expr Symbolic expression to inspect.
/// @return Parsed dot product metadata, or @c std::nullopt if @p expr is not a
/// Lorentz dot product.
std::optional<LorentzDot> parse_dot(const GiNaC::ex &expr);

/// @brief Parse a supported vector expression as a dot-product operand.
///
/// @param expr Symbolic expression to inspect.
/// @return Parsed operand, or @c std::nullopt if @p expr is not a supported
/// vector expression.
std::optional<LorentzOperand> parse_lorentz_operand(const GiNaC::ex &expr);

/// @brief Parse a Lorentz metric tensor expression.
///
/// @param expr Symbolic expression to inspect.
/// @return Parsed metric metadata, or @c std::nullopt if @p expr is not a
/// Lorentz metric tensor.
std::optional<MetricTensor> parse_metric(const GiNaC::ex &expr);

} // namespace spinach
