#pragma once

#include <ginac/ginac.h>

#include <string>

namespace spinach {

/// @file format.hpp
/// @brief LaTeX-like formatting for Spinach expressions.

/// @brief Format a Spinach expression for display.
///
/// Produces LaTeX-like spinor notation, for example
/// @c "-\\langle 1\\,2\\rangle [1\\,2]" for a simplified biform.
///
/// Use GiNaC expressions and simplify_spinor for algebraic work; this
/// function is intended for logging, documentation, and CLI output.
///
/// @param expr Expression to format.
/// @return Formatted string.
std::string format_latex(const GiNaC::ex &expr);

} // namespace spinach
