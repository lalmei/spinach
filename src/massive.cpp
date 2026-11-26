#include <spinach/massive.hpp>

#include <spinach/symbols.hpp>

#include <optional>
#include <string>
#include <utility>

namespace spinach {
namespace {

constexpr char kFieldSep = ':';

std::string encode_pair(const std::string &first, const std::string &second) {
  return first + kFieldSep + second;
}

std::optional<std::pair<std::string, std::string>>
decode_pair(const std::string &encoded) {
  const auto sep = encoded.find(kFieldSep);
  if (sep == std::string::npos) {
    return std::nullopt;
  }
  return std::pair{encoded.substr(0, sep), encoded.substr(sep + 1)};
}

std::string encode_massive_spinor_label(const std::string &momentum,
                                        const std::string &little_group) {
  return encode_pair(momentum, little_group);
}

std::optional<MassiveSpinorLabel>
decode_massive_spinor_label(const std::string &encoded) {
  const auto decoded = decode_pair(encoded);
  if (!decoded) {
    return std::nullopt;
  }
  return MassiveSpinorLabel{decoded->first, decoded->second};
}

} // namespace

GiNaC::ex mspa(const std::string &p, const std::string &little_group_p,
               const std::string &q, const std::string &little_group_q) {
  return make_spinor_symbol(SpinorSymbolKind::MassiveAngle,
                            encode_massive_spinor_label(p, little_group_p),
                            encode_massive_spinor_label(q, little_group_q));
}

GiNaC::ex mspb(const std::string &p, const std::string &little_group_p,
               const std::string &q, const std::string &little_group_q) {
  return make_spinor_symbol(SpinorSymbolKind::MassiveSquare,
                            encode_massive_spinor_label(p, little_group_p),
                            encode_massive_spinor_label(q, little_group_q));
}

GiNaC::ex mass(const std::string &momentum) {
  return make_spinor_symbol(SpinorSymbolKind::Mass, momentum, "");
}

GiNaC::ex lg_eps(const std::string &first, const std::string &second) {
  return make_spinor_symbol(SpinorSymbolKind::LittleGroupEpsilon, first,
                            second);
}

GiNaC::ex epsv(const std::string &momentum,
               const std::string &first_little_group,
               const std::string &second_little_group,
               const std::string &lorentz_index) {
  return make_spinor_symbol(
      SpinorSymbolKind::MassiveVector, encode_pair(momentum, lorentz_index),
      encode_pair(first_little_group, second_little_group));
}

std::optional<MassiveSpinorBracket>
parse_massive_spinor_bracket(const GiNaC::ex &expr) {
  const auto parsed = parse_spinor_symbol(expr);
  if (!parsed) {
    return std::nullopt;
  }

  MassiveBracketKind kind;
  if (parsed->kind == SpinorSymbolKind::MassiveAngle) {
    kind = MassiveBracketKind::Angle;
  } else if (parsed->kind == SpinorSymbolKind::MassiveSquare) {
    kind = MassiveBracketKind::Square;
  } else {
    return std::nullopt;
  }

  const auto left = decode_massive_spinor_label(parsed->first);
  const auto right = decode_massive_spinor_label(parsed->second);
  if (!left || !right) {
    return std::nullopt;
  }

  return MassiveSpinorBracket{kind, *left, *right};
}

std::optional<std::string> parse_mass(const GiNaC::ex &expr) {
  const auto parsed = parse_spinor_symbol(expr);
  if (!parsed || parsed->kind != SpinorSymbolKind::Mass) {
    return std::nullopt;
  }
  return parsed->first;
}

std::optional<std::pair<std::string, std::string>>
parse_lg_eps(const GiNaC::ex &expr) {
  const auto parsed = parse_spinor_symbol(expr);
  if (!parsed || parsed->kind != SpinorSymbolKind::LittleGroupEpsilon) {
    return std::nullopt;
  }
  return std::pair{parsed->first, parsed->second};
}

std::optional<MassiveVector> parse_massive_vector(const GiNaC::ex &expr) {
  const auto parsed = parse_spinor_symbol(expr);
  if (!parsed || parsed->kind != SpinorSymbolKind::MassiveVector) {
    return std::nullopt;
  }

  const auto momentum_lorentz = decode_pair(parsed->first);
  const auto little_group = decode_pair(parsed->second);
  if (!momentum_lorentz || !little_group) {
    return std::nullopt;
  }

  return MassiveVector{momentum_lorentz->first, little_group->first,
                       little_group->second, momentum_lorentz->second};
}

} // namespace spinach
