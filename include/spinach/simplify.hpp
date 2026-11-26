#pragma once

#include <ginac/ginac.h>

namespace spinach {

class KinematicContext;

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

/// @brief Apply Spinach simplification with explicit kinematic assumptions.
///
/// Runs the default simplifier first, then applies conservative rules that
/// require user-declared assumptions from @p context. Currently this adds
/// mass-shell reductions for Lorentz dot products:
/// @c dot(p,p)->0 for massless @c p and @c dot(p,p)->mass(p)^2 for massive
/// @c p.
///
/// @param expr Input expression containing Spinach objects.
/// @param context Explicit kinematic assumptions.
/// @return Simplified expression.
GiNaC::ex simplify_spinor(const GiNaC::ex &expr,
                          const KinematicContext &context);

/// @brief Rewrite bracket products into Mandelstam invariants where applicable.
///
/// Detects products containing @c spa(i,j) * spb(j,i) pairs (in any factor
/// order) and replaces each matched pair with @c sij(i,j). The convention is
/// the massless relation \f$s_{ij} = \langle ij\rangle[ji]\f$.
///
/// Multiple bracket pairs in a single product are all converted. Remaining
/// factors -- numeric, symbolic, or unmatched brackets -- are preserved as
/// coefficients. Expressions inside sums, products, and powers are processed
/// recursively. Does not apply Schouten identities or momentum-conservation
/// elimination; call simplify_spinor afterward if needed.
///
/// @param expr Input expression containing Spinach spinor objects.
/// @return Expression with matching bracket pairs rewritten to @c sij.
GiNaC::ex to_mandelstam(const GiNaC::ex &expr);

} // namespace spinach
