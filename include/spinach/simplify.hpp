#pragma once

#include <ginac/ginac.h>

namespace spinach {

class KinematicContext;

/// @file simplify.hpp
/// @brief Spinor expression simplification.

/// @brief Apply Spinach simplification rules to a GiNaC expression.
///
/// Applies bracket antisymmetry, Schouten identities, Mandelstam symmetry,
/// chain sign conventions, and local tensor rules through sums, products,
/// and powers. Momentum-conservation relations require an explicit context.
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
/// require user-declared assumptions from @p context. Mass-shell declarations
/// reduce diagonal Lorentz dot products. Each declared all-outgoing conserved
/// set supplies the relations \f$\sum_{j\in S}s_{ij}=0\f$ when all its labels
/// are explicitly massless. The projection label \f$i\f$ runs over every
/// declared massless momentum. Invariants use a common lexicographic basis.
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
