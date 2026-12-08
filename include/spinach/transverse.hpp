#pragma once

#include <ginac/ginac.h>

namespace spinach {

/// @file transverse.hpp
/// @brief Euclidean transverse tensors in conventional dimensional regularization.

/// @brief Transverse space of dimension n = 2 - 2 epsilon for D = 4 - 2 epsilon.
class TransverseSpace {
public:
  /// @brief Construct a space using the caller's regulator symbol.
  /// @param epsilon Dimensional regulator.
  explicit TransverseSpace(const GiNaC::symbol &epsilon)
      : dimension_(2 - 2 * epsilon) {}

  /// @brief Return the symbolic transverse dimension.
  GiNaC::ex dimension() const { return dimension_; }

  /// @brief Make a Euclidean transverse index for GiNaC indexed expressions.
  /// @param label Symbol identifying the index.
  GiNaC::idx index(const GiNaC::symbol &label) const {
    return GiNaC::idx(label, dimension_);
  }

  /// @brief Return the transverse Kronecker delta. Repeated indices give its trace.
  /// @param i First index label.
  /// @param j Second index label.
  GiNaC::ex metric(const GiNaC::symbol &i, const GiNaC::symbol &j) const {
    return GiNaC::delta_tensor(index(i), index(j));
  }

  /// @brief Return the isotropic second moment of one transverse unit direction.
  /// @param i First component label.
  /// @param j Second component label.
  GiNaC::ex average_unit_dyad(const GiNaC::symbol &i,
                              const GiNaC::symbol &j) const {
    return metric(i, j) / dimension_;
  }

private:
  GiNaC::ex dimension_;
};

} // namespace spinach
