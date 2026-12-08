#pragma once

#include <ginac/ginac.h>

#include <array>
#include <string>
#include <vector>

/// @file dirac.hpp
/// @brief Dimension-dependent single-line Dirac traces.

namespace spinach {

/// Generator on a closed Dirac line.
enum class DiracKind {
  Index, ///< Gamma carrying a Lorentz index.
  Slash, ///< Slash of a labeled momentum.
  Gamma5 ///< Chirality matrix in the selected prescription.
};

/// Ordered factor on one closed fermion line. Gamma5 uses an empty label.
struct GammaFactor {
  DiracKind kind;    ///< Clifford generator type.
  std::string label; ///< Index or momentum name, empty for gamma5.
};

/// Component of a momentum with a free Lorentz index.
GiNaC::ex indexed_momentum(const std::string &momentum,
                           const std::string &index);

/// Exact single-line trace with tr(1)=4 in the specified Lorentz dimension.
/// A twice-occurring index is summed. Momentum labels denote off-shell vectors.
/// Gamma5 anticommutes and squares to one. Odd gamma5 multiplicity is rejected.
/// Labels must be nonempty and exclude comma. Momentum labels also exclude
/// colon.
GiNaC::ex reduce_dirac_trace(const std::vector<GammaFactor> &word,
                             const GiNaC::ex &dimension);

/// Reduce a trace with HV gamma5 using an ordered, orthonormal Lorentzian
/// four-frame (timelike vector first). The frame fixes the orientation.
GiNaC::ex reduce_dirac_trace_hv(const std::vector<GammaFactor> &word,
                                const GiNaC::ex &dimension,
                                const std::array<std::string, 4> &frame);

} // namespace spinach
