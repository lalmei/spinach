#pragma once

#include <ginac/ginac.h>

#include <string>
#include <string_view>
#include <vector>

namespace spinach {

/// @file expression.hpp
/// @brief Stable flow-YAML interchange for exact massless spinor expressions.

/// @brief Read a decimal integer or fraction with positive denominator.
/// @param text Signed integer or fraction, e.g. `-7/12`, up to 4096 bytes.
/// @return An exact rational. Decimal points and exponents are rejected.
GiNaC::numeric parse_rational(std::string_view text);

/// @brief Encode a GiNaC tree as a deterministic, compact JSON subset of YAML.
///
/// Supports real rational numbers, interned spa/spb/sij atoms with UTF-8
/// labels, sums, products and integer powers from -1024 to 1024. Sorts the
/// children of sums and products by their encodings. Bracket orientation and
/// factorization are preserved. Product signs are normalized, including
/// those of powered sums. The maximum depth is 128 including an implicit
/// product node per term to accommodate sign changes.
///
/// @param expression Tree after GiNaC's eager evaluation.
/// @return A YAML expression node. No domain assumptions are encoded.
std::string encode_expression(const GiNaC::ex &expression);

/// @brief Read the compact syntax emitted by encode_expression.
///
/// An optional accumulator preserves restrictions such as x != 0 in
/// x * x^(-1), lost by eager evaluation. Following GiNaC, 0^0 is undefined.
/// Check collected bases under additional identities and at evaluation points.
/// Use the CLI for general YAML input.
///
/// @param text Encoded expression, with double-quoted operators and scalars.
/// @param nonzero If supplied, append bases of nonpositive powers on success.
/// @return A GiNaC expression using Spinach's interned symbol identities.
GiNaC::ex decode_expression(std::string_view text,
                            std::vector<GiNaC::ex> *nonzero = nullptr);

} // namespace spinach
