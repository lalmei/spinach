#include <spinach/format.hpp>

#include <spinach/chain.hpp>
#include <spinach/massive.hpp>
#include <spinach/symbols.hpp>
#include <spinach/tensor.hpp>

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

namespace spinach {
namespace {

enum class Precedence {
  Sum,
  Product,
  Power,
  Atom,
};

std::string format_expr(const GiNaC::ex &expr, Precedence parent);

struct FormattedFactor {
  int rank;
  std::string key;
  std::string text;
};

std::string label_pair(const SpinorSymbol &symbol) {
  return symbol.first + "\\," + symbol.second;
}

std::string format_massive_spinor_label(const MassiveSpinorLabel &label) {
  return label.momentum + "^{" + label.little_group + "}";
}

std::string format_massive_spinor_bracket(const MassiveSpinorBracket &bracket) {
  const auto labels = format_massive_spinor_label(bracket.left) + "\\," +
                      format_massive_spinor_label(bracket.right);
  if (bracket.kind == MassiveBracketKind::Angle) {
    return "\\langle " + labels + "\\rangle";
  }
  return "[" + labels + "]";
}

std::string format_little_group_epsilon(
    const std::pair<std::string, std::string> &indices) {
  return "\\epsilon^{" + indices.first + indices.second + "}";
}

std::string format_massive_vector(const MassiveVector &vector) {
  return "\\varepsilon^{" + vector.lorentz_index + "}_{" + vector.momentum +
         "," + vector.first_little_group + vector.second_little_group + "}";
}

std::string format_lorentz_operand(const LorentzOperand &operand) {
  switch (operand.kind) {
  case LorentzOperandKind::Momentum:
    return operand.momentum;
  case LorentzOperandKind::MassiveVector:
    return format_massive_vector(
        MassiveVector{operand.momentum, operand.first_little_group,
                      operand.second_little_group, operand.lorentz_index});
  }
  return "";
}

std::string format_lorentz_dot(const LorentzDot &dot_product) {
  return format_lorentz_operand(dot_product.left) + "\\cdot " +
         format_lorentz_operand(dot_product.right);
}

std::string format_metric_tensor(const MetricTensor &metric_tensor) {
  return "g^{" + metric_tensor.first + "\\," + metric_tensor.second + "}";
}

std::string format_gamma_index(const std::string &index) {
  if (index.size() == 1 && index[0] >= '0' && index[0] <= '3') {
    return index;
  }
  return index;
}

std::string format_chain_segment(const ChainSegment &segment) {
  switch (segment.kind) {
  case ChainSegmentKind::Slash:
    return "\\slashed{" + segment.label + "}";
  case ChainSegmentKind::Gamma:
    return "\\gamma^{" + format_gamma_index(segment.label) + "}";
  }
  return "";
}

std::string format_spinor_chain(const SpinorChain &chain) {
  std::ostringstream out;
  out << "\\langle " << chain.left << "|";
  for (const auto &segment : chain.segments) {
    out << format_chain_segment(segment);
  }
  if (!chain.segments.empty()) {
    out << "|";
  }
  out << chain.right << "\\rangle";
  return out.str();
}

std::string format_spinor_symbol(const SpinorSymbol &symbol) {
  switch (symbol.kind) {
  case SpinorSymbolKind::Angle:
    return "\\langle " + label_pair(symbol) + "\\rangle";
  case SpinorSymbolKind::Square:
    return "[" + label_pair(symbol) + "]";
  case SpinorSymbolKind::Mandelstam:
    return "s_{" + symbol.first + symbol.second + "}";
  case SpinorSymbolKind::Chain: {
    const auto chain = parse_spinor_chain(make_spinor_symbol(
        SpinorSymbolKind::Chain, symbol.first, symbol.second));
    if (chain) {
      return format_spinor_chain(*chain);
    }
    return "\\langle " + symbol.first + "\\rangle";
  }
  case SpinorSymbolKind::MassiveAngle:
  case SpinorSymbolKind::MassiveSquare: {
    const auto bracket = parse_massive_spinor_bracket(
        make_spinor_symbol(symbol.kind, symbol.first, symbol.second));
    if (bracket) {
      return format_massive_spinor_bracket(*bracket);
    }
    return symbol.first + "," + symbol.second;
  }
  case SpinorSymbolKind::Mass:
    return "m_{" + symbol.first + "}";
  case SpinorSymbolKind::LittleGroupEpsilon: {
    const auto epsilon = parse_lg_eps(
        make_spinor_symbol(symbol.kind, symbol.first, symbol.second));
    if (epsilon) {
      return format_little_group_epsilon(*epsilon);
    }
    return "\\epsilon^{" + symbol.first + symbol.second + "}";
  }
  case SpinorSymbolKind::MassiveVector: {
    const auto vector = parse_massive_vector(
        make_spinor_symbol(symbol.kind, symbol.first, symbol.second));
    if (vector) {
      return format_massive_vector(*vector);
    }
    return "\\varepsilon_{" + symbol.first + "," + symbol.second + "}";
  }
  case SpinorSymbolKind::LorentzDot: {
    const auto dot_product =
        parse_dot(make_spinor_symbol(symbol.kind, symbol.first, symbol.second));
    if (dot_product) {
      return format_lorentz_dot(*dot_product);
    }
    return symbol.first + "\\cdot " + symbol.second;
  }
  case SpinorSymbolKind::IndexedMomentum:
    return symbol.first + "^{" + symbol.second + "}";
  case SpinorSymbolKind::Metric: {
    const auto metric_tensor = parse_metric(
        make_spinor_symbol(symbol.kind, symbol.first, symbol.second));
    if (metric_tensor) {
      return format_metric_tensor(*metric_tensor);
    }
    return "g^{" + symbol.first + "\\," + symbol.second + "}";
  }
  }
  return "";
}

int symbol_rank(SpinorSymbolKind kind) {
  switch (kind) {
  case SpinorSymbolKind::Angle:
    return 0;
  case SpinorSymbolKind::Square:
    return 1;
  case SpinorSymbolKind::Mandelstam:
    return 2;
  case SpinorSymbolKind::LorentzDot:
    return 3;
  case SpinorSymbolKind::Metric:
    return 4;
  case SpinorSymbolKind::MassiveAngle:
    return 5;
  case SpinorSymbolKind::MassiveSquare:
    return 6;
  case SpinorSymbolKind::LittleGroupEpsilon:
    return 7;
  case SpinorSymbolKind::Mass:
    return 8;
  case SpinorSymbolKind::MassiveVector:
    return 9;
  case SpinorSymbolKind::Chain:
    return 10;
  case SpinorSymbolKind::IndexedMomentum:
    return 11;
  }
  return 11;
}

FormattedFactor format_factor(const GiNaC::ex &factor) {
  if (GiNaC::is_a<GiNaC::numeric>(factor)) {
    const auto text = format_expr(factor, Precedence::Product);
    return {-1, text, text};
  }

  if (const auto spinor_symbol = parse_spinor_symbol(factor)) {
    return {symbol_rank(spinor_symbol->kind),
            spinor_symbol->first + "," + spinor_symbol->second,
            format_spinor_symbol(*spinor_symbol)};
  }

  if (GiNaC::is_a<GiNaC::power>(factor)) {
    if (const auto spinor_symbol = parse_spinor_symbol(factor.op(0))) {
      return {symbol_rank(spinor_symbol->kind),
              spinor_symbol->first + "," + spinor_symbol->second,
              format_expr(factor, Precedence::Product)};
    }
  }

  const auto text = format_expr(factor, Precedence::Product);
  return {11, text, text};
}

std::string parenthesize_if_needed(const std::string &text, Precedence current,
                                   Precedence parent) {
  if (static_cast<int>(current) < static_cast<int>(parent)) {
    return "\\left(" + text + "\\right)";
  }
  return text;
}

std::string format_sum(const GiNaC::ex &expr, Precedence parent) {
  std::ostringstream out;
  for (std::size_t idx = 0; idx < expr.nops(); ++idx) {
    auto term = format_expr(expr.op(idx), Precedence::Sum);
    if (idx == 0) {
      out << term;
      continue;
    }

    if (!term.empty() && term[0] == '-') {
      out << " - " << term.substr(1);
    } else {
      out << " + " << term;
    }
  }
  return parenthesize_if_needed(out.str(), Precedence::Sum, parent);
}

std::string format_product(const GiNaC::ex &expr, Precedence parent) {
  bool negative = false;
  std::vector<FormattedFactor> factors;

  for (std::size_t idx = 0; idx < expr.nops(); ++idx) {
    const auto factor = expr.op(idx);
    if (factor.is_equal(-1)) {
      negative = !negative;
      continue;
    }

    factors.push_back(format_factor(factor));
  }

  if (factors.empty()) {
    return "-1";
  }

  std::stable_sort(factors.begin(), factors.end(),
                   [](const FormattedFactor &lhs, const FormattedFactor &rhs) {
                     if (lhs.rank != rhs.rank) {
                       return lhs.rank < rhs.rank;
                     }
                     return lhs.key < rhs.key;
                   });

  std::ostringstream out;
  for (std::size_t idx = 0; idx < factors.size(); ++idx) {
    if (idx != 0) {
      out << " ";
    }
    out << factors[idx].text;
  }

  const auto text = negative ? "-" + out.str() : out.str();
  return parenthesize_if_needed(text, Precedence::Product, parent);
}

std::string format_negative_power(const GiNaC::ex &expr, Precedence parent) {
  const auto exponent = expr.op(1);
  if (!exponent.is_equal(-1)) {
    return "";
  }

  const auto base = format_expr(expr.op(0), Precedence::Power);
  return parenthesize_if_needed("\\frac{1}{" + base + "}", Precedence::Power,
                                parent);
}

std::string format_power(const GiNaC::ex &expr, Precedence parent) {
  const auto negative_power = format_negative_power(expr, parent);
  if (!negative_power.empty()) {
    return negative_power;
  }

  const auto base = format_expr(expr.op(0), Precedence::Power);
  const auto exponent = format_expr(expr.op(1), Precedence::Sum);
  return parenthesize_if_needed(base + "^{" + exponent + "}", Precedence::Power,
                                parent);
}

std::string format_atom(const GiNaC::ex &expr) {
  const auto spinor_symbol = parse_spinor_symbol(expr);
  if (spinor_symbol) {
    return format_spinor_symbol(*spinor_symbol);
  }

  std::ostringstream out;
  out << expr;
  return out.str();
}

std::string format_expr(const GiNaC::ex &expr, Precedence parent) {
  if (GiNaC::is_a<GiNaC::add>(expr)) {
    return format_sum(expr, parent);
  }
  if (GiNaC::is_a<GiNaC::mul>(expr)) {
    return format_product(expr, parent);
  }
  if (GiNaC::is_a<GiNaC::power>(expr)) {
    return format_power(expr, parent);
  }
  return format_atom(expr);
}

} // namespace

std::string format_latex(const GiNaC::ex &expr) {
  return format_expr(expr, Precedence::Sum);
}

} // namespace spinach
