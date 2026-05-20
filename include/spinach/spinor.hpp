#pragma once

#include <ginac/ginac.h>

#include <string>
#include <vector>

namespace spinach {

/// @file spinor.hpp
/// @brief Bracket and legacy chain constructors for spinor-helicity labels.

/// @brief Build the angle bracket \f$\langle ij\rangle\f$ from string labels.
///
/// Returns a symbolic GiNaC expression. Does not apply simplification rules;
/// call simplify_spinor for canonical ordering or diagonal zeros.
///
/// @param i Left external label.
/// @param j Right external label.
/// @return Symbolic angle bracket.
GiNaC::ex spa(const std::string &i, const std::string &j);

/// @brief Build the angle bracket \f$\langle ij\rangle\f$ from GiNaC symbols.
///
/// @param i Left external label symbol.
/// @param j Right external label symbol.
/// @return Symbolic angle bracket.
GiNaC::ex spa(const GiNaC::symbol &i, const GiNaC::symbol &j);

/// @brief Build the square bracket \f$[ij]\f$ from string labels.
///
/// Returns a symbolic GiNaC expression. Does not apply simplification rules;
/// call simplify_spinor for canonical ordering or diagonal zeros.
///
/// @param i Left external label.
/// @param j Right external label.
/// @return Symbolic square bracket.
GiNaC::ex spb(const std::string &i, const std::string &j);

/// @brief Build the square bracket \f$[ij]\f$ from GiNaC symbols.
///
/// @param i Left external label symbol.
/// @param j Right external label symbol.
/// @return Symbolic square bracket.
GiNaC::ex spb(const GiNaC::symbol &i, const GiNaC::symbol &j);

/// @brief Build the Mandelstam invariant \f$s_{ij}\f$ from string labels.
///
/// The simplifier canonicalizes @c sij("j", "i") to @c sij("i", "j") using
/// lexicographic label ordering.
///
/// @param i First external label.
/// @param j Second external label.
/// @return Symbolic Mandelstam invariant.
GiNaC::ex sij(const std::string &i, const std::string &j);

/// @brief Build the Mandelstam invariant \f$s_{ij}\f$ from GiNaC symbols.
///
/// @param i First external label symbol.
/// @param j Second external label symbol.
/// @return Symbolic Mandelstam invariant.
GiNaC::ex sij(const GiNaC::symbol &i, const GiNaC::symbol &j);

/// @brief Build a spinor chain from a pipe-separated label list.
///
/// @c spinor_chain({"i", "P", "j"}) is sugar for a chain whose middle labels
/// are slash insertions. Prefer chain_slash and chain_gamma for
/// structured construction.
///
/// @param labels Endpoint and insertion labels in order.
/// @return Symbolic spinor chain expression.
GiNaC::ex spinor_chain(const std::vector<std::string> &labels);

} // namespace spinach
