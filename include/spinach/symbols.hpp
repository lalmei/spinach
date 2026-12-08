#pragma once

#include <ginac/ginac.h>

#include <optional>
#include <string>

namespace spinach {

/// @file symbols.hpp
/// @brief Internal symbol registry helpers (advanced use).

/// @brief Kind of interned Spinach symbol stored in GiNaC.
enum class SpinorSymbolKind {
  Angle,              ///< Angle bracket symbol.
  Square,             ///< Square bracket symbol.
  Mandelstam,         ///< Mandelstam invariant symbol.
  Chain,              ///< Spinor chain symbol.
  MassiveAngle,       ///< Massive angle bracket symbol.
  MassiveSquare,      ///< Massive square bracket symbol.
  Mass,               ///< Massive momentum mass symbol.
  LittleGroupEpsilon, ///< Little-group epsilon tensor symbol.
  MassiveVector,      ///< Massive vector polarization symbol.
  LorentzDot,         ///< Lorentz dot product symbol.
  Metric,             ///< Lorentz metric tensor symbol.
  IndexedMomentum,    ///< Momentum component with a free Lorentz index.
};

/// @brief Parsed interned Spinach symbol metadata.
struct SpinorSymbol {
  SpinorSymbolKind kind; ///< Symbol category.
  std::string first;     ///< Primary label or encoded payload.
  std::string second;    ///< Secondary label when applicable.
};

/// @brief Parse a GiNaC expression into interned Spinach symbol metadata.
///
/// This is a low-level helper for tooling and tests. Prefer the public
/// constructors in spinor.hpp, chain.hpp, massive.hpp, and tensor.hpp for
/// normal use.
///
/// @param expr Symbolic expression to inspect.
/// @return Parsed metadata, or @c std::nullopt if @p expr is not recognized.
std::optional<SpinorSymbol> parse_spinor_symbol(const GiNaC::ex &expr);

/// @brief Construct an interned Spinach symbol directly.
///
/// @param kind Symbol category.
/// @param first Primary label or encoded payload.
/// @param second Secondary label when applicable.
/// @return Symbolic GiNaC expression.
GiNaC::ex make_spinor_symbol(SpinorSymbolKind kind, const std::string &first,
                             const std::string &second);

} // namespace spinach
