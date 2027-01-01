#pragma once
#include <spinach/search.hpp>

namespace spinach::detail {
using Labels = std::vector<std::string>;

/// Orient leaves only, leaving all Schouten choices to explicit moves.
GiNaC::ex orient(const GiNaC::ex &e, const KinematicContext &context);
using Powers = std::map<GiNaC::ex, int, GiNaC::ex_is_less>;
Powers powers(const GiNaC::ex &term);
Labels domain(const Amplitude &input);
std::set<Labels> groups(const KinematicContext &context);
GiNaC::ex cancel(const GiNaC::ex &expression);
GiNaC::ex factor_common(const GiNaC::ex &expanded);
GiNaC::ex expand_terms(const GiNaC::ex &expression);
} // namespace spinach::detail
