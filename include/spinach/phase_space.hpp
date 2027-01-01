#pragma once

#include <ginac/ginac.h>

#include <array>
#include <map>
#include <string>
#include <vector>

namespace spinach {

/// @file phase_space.hpp
/// @brief Evaluate massless bracket expressions on labelled spinor pairs.

/// @brief Independent spinors whose outer product is an outgoing momentum.
///
/// The angle bracket is det(angle_i, angle_j) and the square bracket is
/// det(square_j, square_i), so \f$s_{ij} = \langle ij\rangle[ji]\f$ in
/// signature (+---).
struct MasslessSpinors {
  std::array<GiNaC::numeric, 2> angle;  ///< Undotted column spinor.
  std::array<GiNaC::numeric, 2> square; ///< Dotted row spinor.
};

/// @brief Labelled all-outgoing spinors, with no implicit conservation law.
using PhaseSpace = std::map<std::string, MasslessSpinors>;

/// @brief Factor a nonzero null momentum without taking square roots.
///
/// Uses the largest entry of the momentum matrix as a pivot. This fixes a
/// little-group convention which may differ between momenta. For inexact
/// input the reconstructed matrix agrees at the pivot row and column, with
/// a possible residual of at most tolerance / |pivot| in the last entry
/// before rounding.
///
/// @param energy Time component, negative for incoming physical legs.
/// @param px First spatial component.
/// @param py Second spatial component.
/// @param pz Third spatial component.
/// @param tolerance Absolute bound on |p^2|, zero for exact checks.
/// @return Spinors for the matrix `[[E+pz, px-i py], [px+i py, E-pz]]`.
/// @throws std::invalid_argument On a zero or off-shell vector or bad
/// tolerance.
MasslessSpinors massless_spinors(const GiNaC::numeric &energy,
                                 const GiNaC::numeric &px,
                                 const GiNaC::numeric &py,
                                 const GiNaC::numeric &pz,
                                 const GiNaC::numeric &tolerance = 0);

/// @brief Check the sum of the four entries of the momentum matrices
/// separately.
///
/// @param point Spinors in the conservation relation, excluding spectators.
/// @param tolerance Nonnegative absolute bound for each complex residual.
/// @return True when every entry of the summed matrix is within tolerance.
/// @throws std::invalid_argument On a negative or complex tolerance.
bool conserves_momentum(const PhaseSpace &point,
                        const GiNaC::numeric &tolerance = 0);

/// @brief Convert spinor components to CLN floats at current GiNaC::Digits.
///
/// Set the precision before conversion. Converting already rounded input
/// cannot recover lost digits. This function leaves global precision alone.
/// @param point Spinors, preferably exact complex rationals.
/// @return A copy with evalf applied to each component.
PhaseSpace approximate_phase_space(const PhaseSpace &point);

/// @brief Evaluate a rational expression in spa, spb and sij at a point.
///
/// Complex-rational inputs stay exact. For floating inputs only actual zeros
/// are rejected, so check near-pole conditioning separately. GiNaC may
/// cancel factors at construction time. Pass those original domain guards
/// explicitly. Momentum conservation is checked separately.
///
/// @param expression Sums, products and integer powers of brackets and numbers.
/// @param point Spinors keyed by the expression's labels.
/// @param nonzero Expressions that must be nonzero, even after cancellation.
/// @return The exact or floating complex value.
/// @throws std::invalid_argument On unsupported syntax or missing labels.
/// @throws std::domain_error On a zero guard or a vanishing denominator.
GiNaC::numeric evaluate_massless(const GiNaC::ex &expression,
                                 const PhaseSpace &point,
                                 const std::vector<GiNaC::ex> &nonzero = {});

} // namespace spinach
