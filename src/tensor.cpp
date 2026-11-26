#include <spinach/tensor.hpp>

#include <spinach/massive.hpp>
#include <spinach/symbols.hpp>

#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace spinach {
namespace {

constexpr char kFieldSep = ':';

std::vector<std::string> split_fields(const std::string &encoded) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= encoded.size()) {
    const auto sep = encoded.find(kFieldSep, start);
    if (sep == std::string::npos) {
      fields.push_back(encoded.substr(start));
      break;
    }
    fields.push_back(encoded.substr(start, sep - start));
    start = sep + 1;
  }
  return fields;
}

std::string encode_lorentz_operand(const LorentzOperand &operand) {
  switch (operand.kind) {
  case LorentzOperandKind::Momentum:
    return "mom:" + operand.momentum;
  case LorentzOperandKind::MassiveVector:
    return "epsv:" + operand.momentum + kFieldSep + operand.lorentz_index +
           kFieldSep + operand.first_little_group + kFieldSep +
           operand.second_little_group;
  }
  return "";
}

std::optional<LorentzOperand>
decode_lorentz_operand(const std::string &encoded) {
  const auto fields = split_fields(encoded);
  if (fields.size() == 2 && fields[0] == "mom") {
    return momentum_operand(fields[1]);
  }
  if (fields.size() == 5 && fields[0] == "epsv") {
    return LorentzOperand{LorentzOperandKind::MassiveVector, fields[1],
                          fields[3], fields[4], fields[2]};
  }
  return std::nullopt;
}

LorentzOperand require_lorentz_operand(const GiNaC::ex &expr) {
  const auto operand = parse_lorentz_operand(expr);
  if (!operand) {
    throw std::invalid_argument(
        "dot operands must be momentum labels or supported vector expressions");
  }
  return *operand;
}

} // namespace

LorentzOperand momentum_operand(const std::string &label) {
  return LorentzOperand{LorentzOperandKind::Momentum, label, "", "", ""};
}

GiNaC::ex dot(const std::string &first, const std::string &second) {
  return dot(momentum_operand(first), momentum_operand(second));
}

GiNaC::ex dot(const LorentzOperand &first, const LorentzOperand &second) {
  return make_spinor_symbol(SpinorSymbolKind::LorentzDot,
                            encode_lorentz_operand(first),
                            encode_lorentz_operand(second));
}

GiNaC::ex dot(const std::string &momentum, const GiNaC::ex &vector) {
  return dot(momentum_operand(momentum), require_lorentz_operand(vector));
}

GiNaC::ex dot(const GiNaC::ex &vector, const std::string &momentum) {
  return dot(require_lorentz_operand(vector), momentum_operand(momentum));
}

GiNaC::ex dot(const GiNaC::ex &first, const GiNaC::ex &second) {
  return dot(require_lorentz_operand(first), require_lorentz_operand(second));
}

GiNaC::ex metric(const std::string &first, const std::string &second) {
  return make_spinor_symbol(SpinorSymbolKind::Metric, first, second);
}

std::optional<LorentzDot> parse_dot(const GiNaC::ex &expr) {
  const auto parsed = parse_spinor_symbol(expr);
  if (!parsed || parsed->kind != SpinorSymbolKind::LorentzDot) {
    return std::nullopt;
  }

  const auto left = decode_lorentz_operand(parsed->first);
  const auto right = decode_lorentz_operand(parsed->second);
  if (!left || !right) {
    return std::nullopt;
  }

  return LorentzDot{*left, *right};
}

std::optional<LorentzOperand> parse_lorentz_operand(const GiNaC::ex &expr) {
  const auto vector = parse_massive_vector(expr);
  if (!vector) {
    return std::nullopt;
  }

  return LorentzOperand{LorentzOperandKind::MassiveVector, vector->momentum,
                        vector->first_little_group, vector->second_little_group,
                        vector->lorentz_index};
}

std::optional<MetricTensor> parse_metric(const GiNaC::ex &expr) {
  const auto parsed = parse_spinor_symbol(expr);
  if (!parsed || parsed->kind != SpinorSymbolKind::Metric) {
    return std::nullopt;
  }
  return MetricTensor{parsed->first, parsed->second};
}

} // namespace spinach
