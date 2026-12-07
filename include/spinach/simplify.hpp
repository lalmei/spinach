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
/// Matching pairs combine according to their integer multiplicities in the
/// numerator or denominator. Unmatched bracket powers and other factors
/// keep their multiplicities. Sums, products, and powers are processed
/// recursively. Call simplify_spinor afterward for Schouten reduction, or
/// simplify_spinor with a KinematicContext for momentum-conservation rules.
///
/// @param expr Input expression containing Spinach spinor objects.
/// @return Expression with matching bracket pairs rewritten to @c sij.
GiNaC::ex to_mandelstam(const GiNaC::ex &expr);

} // namespace spinach
