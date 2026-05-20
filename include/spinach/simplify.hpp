#pragma once

#include <ginac/ginac.h>

namespace spinach {

/// @file simplify.hpp
/// @brief Spinor expression simplification.

/// @brief Apply Spinach simplification rules to a GiNaC expression.
///
/// Runs a fixed sequence of rewrite rules (antisymmetry, Schouten identities,
/// Mandelstam canonicalization, chain sign conventions, and related algebra)
/// until no further reduction is possible.
///
/// The result is suitable for equality checks with @c GiNaC::ex::is_equal after
/// both sides have been simplified.
///
/// @param expr Input expression containing Spinach spinor objects.
/// @return Simplified expression.
GiNaC::ex simplify_spinor(const GiNaC::ex &expr);

/// @brief Rewrite bracket products into Mandelstam invariants where applicable.
///
/// Detects products of the form @c spa(i,j) * spb(j,i) (in either factor order)
/// and replaces them with @c sij(i,j). The convention is the massless relation
/// \f$s_{ij} = \langle ij\rangle[ji]\f$.
///
/// Other factors in a product must be numeric. Expressions inside sums, products,
/// and powers are processed recursively. Does not apply Schouten identities or
/// momentum-conservation elimination; call simplify_spinor afterward if needed.
///
/// @param expr Input expression containing Spinach spinor objects.
/// @return Expression with matching bracket pairs rewritten to @c sij.
GiNaC::ex to_mandelstam(const GiNaC::ex &expr);

} // namespace spinach
