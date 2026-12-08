#include <spinach/symbols.hpp>

#include <ginac/ginac.h>

#include <charconv>
#include <map>
#include <mutex>
#include <sstream>

namespace spinach {
namespace {

constexpr const char *kPrefix = "__spinach_";

std::string kind_name(SpinorSymbolKind kind) {
  switch (kind) {
  case SpinorSymbolKind::Angle:
    return "spa";
  case SpinorSymbolKind::Square:
    return "spb";
  case SpinorSymbolKind::Mandelstam:
    return "sij";
  case SpinorSymbolKind::Chain:
    return "chain";
  case SpinorSymbolKind::MassiveAngle:
    return "mspa";
  case SpinorSymbolKind::MassiveSquare:
    return "mspb";
  case SpinorSymbolKind::Mass:
    return "mass";
  case SpinorSymbolKind::LittleGroupEpsilon:
    return "lgeps";
  case SpinorSymbolKind::MassiveVector:
    return "epsv";
  case SpinorSymbolKind::LorentzDot:
    return "dot";
  case SpinorSymbolKind::IndexedMomentum:
    return "pindex";
  case SpinorSymbolKind::Metric:
    return "metric";
  }
  return "unknown";
}

std::optional<SpinorSymbolKind> parse_kind(const std::string &name) {
  if (name == "spa") {
    return SpinorSymbolKind::Angle;
  }
  if (name == "spb") {
    return SpinorSymbolKind::Square;
  }
  if (name == "sij") {
    return SpinorSymbolKind::Mandelstam;
  }
  if (name == "chain") {
    return SpinorSymbolKind::Chain;
  }
  if (name == "mspa") {
    return SpinorSymbolKind::MassiveAngle;
  }
  if (name == "mspb") {
    return SpinorSymbolKind::MassiveSquare;
  }
  if (name == "mass") {
    return SpinorSymbolKind::Mass;
  }
  if (name == "lgeps") {
    return SpinorSymbolKind::LittleGroupEpsilon;
  }
  if (name == "epsv") {
    return SpinorSymbolKind::MassiveVector;
  }
  if (name == "dot") {
    return SpinorSymbolKind::LorentzDot;
  }
  if (name == "pindex") {
    return SpinorSymbolKind::IndexedMomentum;
  }
  if (name == "metric") {
    return SpinorSymbolKind::Metric;
  }
  return std::nullopt;
}

GiNaC::ex intern_symbol(const std::string &name) {
  static std::mutex mutex;
  static std::map<std::string, GiNaC::symbol> symbols;

  std::lock_guard<std::mutex> lock(mutex);
  const auto [it, inserted] = symbols.emplace(name, GiNaC::symbol(name));
  (void)inserted;
  return it->second;
}

} // namespace

GiNaC::ex make_spinor_symbol(SpinorSymbolKind kind, const std::string &first,
                             const std::string &second) {
  std::string tag = kPrefix + kind_name(kind);
  if (first.find(',') != std::string::npos) {
    tag += "#" + std::to_string(first.size());
  }
  return intern_symbol(tag + "(" + first + "," + second + ")");
}

std::optional<SpinorSymbol> parse_spinor_symbol(const GiNaC::ex &expr) {
  if (!GiNaC::is_a<GiNaC::symbol>(expr)) {
    return std::nullopt;
  }

  const auto name = GiNaC::ex_to<GiNaC::symbol>(expr).get_name();
  const std::string prefix(kPrefix);
  if (name.rfind(prefix, 0) != 0) {
    return std::nullopt;
  }

  const auto open = name.find('(', prefix.size());
  if (open == std::string::npos || name.back() != ')') {
    return std::nullopt;
  }
  const auto tag = name.substr(prefix.size(), open - prefix.size());
  const auto marker = tag.find('#');
  const auto kind = parse_kind(tag.substr(0, marker));
  auto comma = name.find(',', open + 1);
  if (marker != std::string::npos) {
    std::size_t length = 0;
    const auto end = tag.data() + tag.size();
    const auto parsed = std::from_chars(tag.data() + marker + 1, end, length);
    if (parsed.ec != std::errc{} || parsed.ptr != end ||
        length >= name.size() - open - 1) {
      return std::nullopt;
    }
    comma = open + 1 + length;
  }
  const auto close = name.size() - 1;
  if (comma >= close || name[comma] != ',') {
    return std::nullopt;
  }
  if (!kind) {
    return std::nullopt;
  }

  return SpinorSymbol{*kind, name.substr(open + 1, comma - open - 1),
                      name.substr(comma + 1, close - comma - 1)};
}

} // namespace spinach
