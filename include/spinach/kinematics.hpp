#pragma once

#include <set>
#include <string>
#include <vector>

namespace spinach {

/// @file kinematics.hpp
/// @brief Explicit kinematic assumptions for opt-in simplification.

/// @brief User-owned set of kinematic assumptions.
///
/// The default simplifier remains assumption-free where possible. A
/// KinematicContext records explicit facts such as which momentum labels are
/// massless or massive, and can be passed to the context-aware simplifier
/// overload for rules that are not safe globally.
class KinematicContext {
public:
  /// @brief Mark a momentum label as massless.
  ///
  /// @param label Momentum label.
  /// @return This context, for fluent construction.
  KinematicContext &assume_massless(const std::string &label);

  /// @brief Mark a momentum label as massive.
  ///
  /// @param label Momentum label.
  /// @return This context, for fluent construction.
  KinematicContext &assume_massive(const std::string &label);

  /// @brief Record labels participating in one momentum-conservation relation.
  ///
  /// The momenta are all outgoing and sum to zero. The contextual Mandelstam
  /// rule uses sets of at least two distinct, nonempty labels whose members
  /// are all explicitly massless. It projects each eligible sum onto every
  /// declared massless momentum, including spectators. Other declarations
  /// are stored unchanged.
  ///
  /// @param labels Momentum labels in the all-outgoing sum.
  /// @return This context, for fluent construction.
  KinematicContext &
  assume_momentum_conservation(const std::vector<std::string> &labels);

  /// @brief Check whether a momentum label was declared massless.
  ///
  /// @param label Momentum label.
  /// @return True if @p label has a massless assumption.
  bool is_massless(const std::string &label) const;

  /// @brief Check whether a momentum label was declared massive.
  ///
  /// @param label Momentum label.
  /// @return True if @p label has a massive assumption.
  bool is_massive(const std::string &label) const;

  /// @brief Access declared massless momentum labels.
  ///
  /// @return Labels with massless assumptions.
  const std::set<std::string> &massless_labels() const;

  /// @brief Access declared massive momentum labels.
  ///
  /// @return Labels with massive assumptions.
  const std::set<std::string> &massive_labels() const;

  /// @brief Access declared momentum-conservation label sets.
  ///
  /// @return Momentum-conservation declarations.
  const std::vector<std::vector<std::string>> &
  momentum_conservation_sets() const;

private:
  std::set<std::string> massless_;
  std::set<std::string> massive_;
  std::vector<std::vector<std::string>> momentum_conservation_sets_;
};

} // namespace spinach
