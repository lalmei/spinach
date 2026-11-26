#pragma once

#include <ginac/ginac.h>

#include <optional>
#include <string>
#include <utility>

namespace spinach {

/// @file massive.hpp
/// @brief Massive spinor-helicity building blocks.

/// @brief Kind of massive spinor bracket.
enum class MassiveBracketKind {
  Angle,  ///< Massive angle bracket \f$\langle p^I q^J\rangle\f$.
  Square, ///< Massive square bracket \f$[p^I q^J]\f$.
};

/// @brief Momentum label plus little-group index for one massive spinor.
struct MassiveSpinorLabel {
  std::string momentum;     ///< Momentum or particle label.
  std::string little_group; ///< SU(2) little-group index label.
};

/// @brief Parsed massive spinor bracket metadata.
struct MassiveSpinorBracket {
  MassiveBracketKind kind;  ///< Bracket type.
  MassiveSpinorLabel left;  ///< Left spinor label.
  MassiveSpinorLabel right; ///< Right spinor label.
};

/// @brief Parsed massive vector polarization metadata.
struct MassiveVector {
  std::string momentum;            ///< Vector momentum label.
  std::string first_little_group;  ///< First little-group index.
  std::string second_little_group; ///< Second little-group index.
  std::string lorentz_index;       ///< Lorentz index label.
};

/// @brief Build a massive angle bracket \f$\langle p^I q^J\rangle\f$.
///
/// @param p Left momentum label.
/// @param little_group_p Left little-group index label.
/// @param q Right momentum label.
/// @param little_group_q Right little-group index label.
/// @return Symbolic massive angle bracket.
GiNaC::ex mspa(const std::string &p, const std::string &little_group_p,
               const std::string &q, const std::string &little_group_q);

/// @brief Build a massive square bracket \f$[p^I q^J]\f$.
///
/// @param p Left momentum label.
/// @param little_group_p Left little-group index label.
/// @param q Right momentum label.
/// @param little_group_q Right little-group index label.
/// @return Symbolic massive square bracket.
GiNaC::ex mspb(const std::string &p, const std::string &little_group_p,
               const std::string &q, const std::string &little_group_q);

/// @brief Build a symbolic mass \f$m_p\f$ for a massive momentum label.
///
/// @param momentum Momentum label.
/// @return Symbolic mass.
GiNaC::ex mass(const std::string &momentum);

/// @brief Build a little-group epsilon tensor \f$\epsilon^{IJ}\f$.
///
/// @param first First little-group index label.
/// @param second Second little-group index label.
/// @return Symbolic little-group epsilon tensor.
GiNaC::ex lg_eps(const std::string &first, const std::string &second);

/// @brief Build a massive vector polarization \f$\varepsilon^\mu_{p,IJ}\f$.
///
/// The two little-group indices are treated as a symmetric spin-1 pair by
/// simplify_spinor. Transversality is represented through Lorentz dot products
/// in tensor.hpp. The tensor simplifier can also contract a unique metric into
/// the explicit Lorentz index. Normalization and polarization-sum identities
/// are not applied yet.
///
/// @param momentum Vector momentum label.
/// @param first_little_group First little-group index label.
/// @param second_little_group Second little-group index label.
/// @param lorentz_index Lorentz index label.
/// @return Symbolic massive vector polarization.
GiNaC::ex epsv(const std::string &momentum,
               const std::string &first_little_group,
               const std::string &second_little_group,
               const std::string &lorentz_index);

/// @brief Parse a massive spinor bracket expression.
///
/// @param expr Symbolic expression to inspect.
/// @return Parsed bracket metadata, or @c std::nullopt if @p expr is not a
/// massive spinor bracket.
std::optional<MassiveSpinorBracket>
parse_massive_spinor_bracket(const GiNaC::ex &expr);

/// @brief Parse a symbolic mass expression.
///
/// @param expr Symbolic expression to inspect.
/// @return Momentum label, or @c std::nullopt if @p expr is not a mass symbol.
std::optional<std::string> parse_mass(const GiNaC::ex &expr);

/// @brief Parse a little-group epsilon tensor expression.
///
/// @param expr Symbolic expression to inspect.
/// @return Little-group index pair, or @c std::nullopt if @p expr is not a
/// little-group epsilon tensor.
std::optional<std::pair<std::string, std::string>>
parse_lg_eps(const GiNaC::ex &expr);

/// @brief Parse a massive vector polarization expression.
///
/// @param expr Symbolic expression to inspect.
/// @return Parsed vector metadata, or @c std::nullopt if @p expr is not a
/// massive vector polarization.
std::optional<MassiveVector> parse_massive_vector(const GiNaC::ex &expr);

} // namespace spinach
