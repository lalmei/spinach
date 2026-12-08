#include <CLI/CLI.hpp>
#include <ginac/ginac.h>
#include <spinach/spinach.hpp>
#include <yaml-cpp/yaml.h>

#include <exception>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

enum class OutputFormat {
  Internal,
  Latex,
};

OutputFormat parse_output_format(const std::string &format) {
  if (format == "internal") {
    return OutputFormat::Internal;
  }
  if (format == "latex") {
    return OutputFormat::Latex;
  }
  throw std::runtime_error("unknown output format: " + format);
}

std::string require_label(const YAML::Node &node, const std::string &context) {
  if (!node || !node.IsScalar()) {
    throw std::runtime_error(context + " must be a scalar label");
  }
  return node.as<std::string>();
}

std::vector<std::string> require_labels(const YAML::Node &node,
                                        const std::string &context) {
  if (!node || !node.IsSequence()) {
    throw std::runtime_error(context + " must be a sequence of labels");
  }

  std::vector<std::string> labels;
  labels.reserve(node.size());
  for (std::size_t idx = 0; idx < node.size(); ++idx) {
    labels.push_back(
        require_label(node[idx], context + "[" + std::to_string(idx) + "]"));
  }
  return labels;
}

std::pair<std::string, std::string>
require_label_pair(const YAML::Node &node, const std::string &context) {
  const auto labels = require_labels(node, context);
  if (labels.size() != 2) {
    throw std::runtime_error(context + " must contain exactly two labels");
  }
  return {labels[0], labels[1]};
}

struct DotOperand {
  bool is_momentum;
  std::string momentum;
  GiNaC::ex vector;
};

class ExpressionParser {
public:
  explicit ExpressionParser(const spinach::KinematicContext &context)
      : context_(context) {}
  GiNaC::ex parse_expression(const YAML::Node &node);

private:
  const spinach::KinematicContext &context_;
  std::map<std::string, GiNaC::symbol> symbols_;

  void require_null_momentum(const std::string &label) const {
    if (context_.is_massive(label)) {
      throw std::runtime_error(
          "massless spinor operation on declared massive momentum: " + label);
    }
  }

  GiNaC::ex symbol(const std::string &name) {
    return symbols_.try_emplace(name, name).first->second;
  }

  DotOperand parse_dot_operand(const YAML::Node &node,
                               const std::string &context);
  GiNaC::ex parse_dot_product(const YAML::Node &node);
  GiNaC::ex parse_sum(const YAML::Node &node);
  GiNaC::ex parse_product(const YAML::Node &node);
  GiNaC::ex parse_dirac_trace(const YAML::Node &node);
  GiNaC::ex parse_power(const YAML::Node &node);
  GiNaC::ex parse_expression_map(const YAML::Node &node);
};

DotOperand ExpressionParser::parse_dot_operand(const YAML::Node &node,
                                               const std::string &context) {
  if (!node) {
    throw std::runtime_error(context + " is missing");
  }
  if (node.IsScalar()) {
    return DotOperand{true, node.as<std::string>(), 0};
  }
  if (node.IsMap()) {
    return DotOperand{false, "", parse_expression(node)};
  }
  throw std::runtime_error(context +
                           " must be a momentum label or vector expression");
}

GiNaC::ex ExpressionParser::parse_dot_product(const YAML::Node &node) {
  if (!node || !node.IsSequence() || node.size() != 2) {
    throw std::runtime_error("dot must contain exactly two operands");
  }

  const auto left = parse_dot_operand(node[0], "dot[0]");
  const auto right = parse_dot_operand(node[1], "dot[1]");

  if (left.is_momentum && right.is_momentum) {
    return spinach::dot(left.momentum, right.momentum);
  }
  if (left.is_momentum) {
    return spinach::dot(left.momentum, right.vector);
  }
  if (right.is_momentum) {
    return spinach::dot(left.vector, right.momentum);
  }
  return spinach::dot(left.vector, right.vector);
}

GiNaC::ex ExpressionParser::parse_sum(const YAML::Node &node) {
  if (!node || !node.IsSequence()) {
    throw std::runtime_error("add must be a sequence of expressions");
  }

  GiNaC::ex result = 0;
  for (const auto &term : node) {
    result += parse_expression(term);
  }
  return result;
}

GiNaC::ex ExpressionParser::parse_product(const YAML::Node &node) {
  if (!node || !node.IsSequence()) {
    throw std::runtime_error("mul must be a sequence of expressions");
  }

  GiNaC::ex result = 1;
  for (const auto &factor : node) {
    result *= parse_expression(factor);
  }
  return result;
}

GiNaC::ex ExpressionParser::parse_power(const YAML::Node &node) {
  if (node.IsSequence() && node.size() == 2) {
    return GiNaC::pow(parse_expression(node[0]), parse_expression(node[1]));
  }

  if (node.IsMap() && node["base"] && node["exponent"]) {
    return GiNaC::pow(parse_expression(node["base"]),
                      parse_expression(node["exponent"]));
  }

  throw std::runtime_error(
      "pow must be [base, exponent] or {base: ..., exponent: ...}");
}

std::vector<spinach::GammaFactor> parse_dirac_word(const YAML::Node &node) {
  if (!node.IsSequence())
    throw std::runtime_error("dirac_trace word must be an ordered sequence");
  std::vector<spinach::GammaFactor> word;
  for (const auto &factor : node) {
    if (factor.IsScalar() && factor.as<std::string>() == "gamma5") {
      word.push_back({spinach::DiracKind::Gamma5, ""});
    } else if (factor.IsMap() && factor.size() == 1 && factor["gamma"]) {
      word.push_back(
          {spinach::DiracKind::Index, require_label(factor["gamma"], "gamma")});
    } else if (factor.IsMap() && factor.size() == 1 && factor["slash"]) {
      word.push_back(
          {spinach::DiracKind::Slash, require_label(factor["slash"], "slash")});
    } else {
      throw std::runtime_error(
          "expected gamma, slash, or gamma5 in dirac_trace");
    }
  }
  return word;
}

GiNaC::ex ExpressionParser::parse_dirac_trace(const YAML::Node &node) {
  if (!node.IsMap() || !node["dimension"] ||
      node["word"].IsDefined() == node["terms"].IsDefined())
    throw std::runtime_error(
        "dirac_trace requires a dimension and exactly one of word or terms");
  for (const auto &entry : node) {
    const auto key = entry.first.as<std::string>();
    if (key != "word" && key != "terms" && key != "dimension" &&
        key != "hv_frame")
      throw std::runtime_error("unknown dirac_trace option: " + key);
  }
  const auto dimension = parse_expression(node["dimension"]);
  std::optional<std::array<std::string, 4>> frame;
  if (node["hv_frame"]) {
    const auto axes = require_labels(node["hv_frame"], "hv_frame");
    if (axes.size() != 4)
      throw std::runtime_error("hv_frame requires four ordered vectors");
    frame = {{axes[0], axes[1], axes[2], axes[3]}};
  }
  if (node["word"]) {
    const auto word = parse_dirac_word(node["word"]);
    return frame ? spinach::reduce_dirac_trace_hv(word, dimension, *frame)
                 : spinach::reduce_dirac_trace(word, dimension);
  }
  if (!node["terms"].IsSequence())
    throw std::runtime_error("dirac_trace terms must be a sequence");
  std::vector<spinach::WeightedTrace> terms;
  for (const auto &term : node["terms"]) {
    if (!term.IsMap() || term.size() != 2 || !term["coefficient"] ||
        !term["word"])
      throw std::runtime_error(
          "each dirac_trace term requires coefficient and word");
    terms.push_back({parse_expression(term["coefficient"]),
                     parse_dirac_word(term["word"])});
  }
  return spinach::reduce_dirac_sum(std::move(terms), dimension, frame);
}

GiNaC::ex ExpressionParser::parse_expression_map(const YAML::Node &node) {
  if (node.size() != 1) {
    throw std::runtime_error(
        "expression maps must contain exactly one operator");
  }

  const auto entry = *node.begin();
  const auto op = entry.first.as<std::string>();
  const auto value = entry.second;

  if (op == "spa" || op == "spb") {
    const auto [first, second] = require_label_pair(value, op);
    require_null_momentum(first);
    require_null_momentum(second);
    return op == "spa" ? spinach::spa(first, second)
                       : spinach::spb(first, second);
  }

  if (op == "sij") {
    const auto [first, second] = require_label_pair(value, "sij");
    return spinach::sij(first, second);
  }

  if (op == "mspa") {
    const auto labels = require_labels(value, "mspa");
    if (labels.size() != 4) {
      throw std::runtime_error(
          "mspa must contain momentum, index, momentum, index");
    }
    return spinach::mspa(labels[0], labels[1], labels[2], labels[3]);
  }

  if (op == "mspb") {
    const auto labels = require_labels(value, "mspb");
    if (labels.size() != 4) {
      throw std::runtime_error(
          "mspb must contain momentum, index, momentum, index");
    }
    return spinach::mspb(labels[0], labels[1], labels[2], labels[3]);
  }

  if (op == "mass") {
    return spinach::mass(require_label(value, "mass"));
  }

  if (op == "lg_eps") {
    const auto [first, second] = require_label_pair(value, "lg_eps");
    return spinach::lg_eps(first, second);
  }

  if (op == "epsv") {
    const auto labels = require_labels(value, "epsv");
    if (labels.size() != 4) {
      throw std::runtime_error("epsv must contain momentum, first index, "
                               "second index, lorentz index");
    }
    return spinach::epsv(labels[0], labels[1], labels[2], labels[3]);
  }

  if (op == "dot") {
    return parse_dot_product(value);
  }

  if (op == "metric") {
    const auto [first, second] = require_label_pair(value, "metric");
    return spinach::metric(first, second);
  }

  if (op == "dirac_trace") {
    return parse_dirac_trace(value);
  }

  if (op == "chain") {
    return spinach::spinor_chain(require_labels(value, "chain"));
  }

  if (op == "chain_endpoints") {
    const auto labels = require_labels(value, "chain_endpoints");
    if (labels.size() != 2) {
      throw std::runtime_error(
          "chain_endpoints must contain exactly two labels");
    }
    return spinach::chain(labels[0], labels[1]);
  }

  if (op == "chain_slash") {
    if (!value || !value.IsMap()) {
      throw std::runtime_error("chain_slash must be a map");
    }
    return spinach::chain_slash(
        require_label(value["left"], "chain_slash.left"),
        require_label(value["momentum"], "chain_slash.momentum"),
        require_label(value["right"], "chain_slash.right"));
  }

  if (op == "chain_gamma") {
    if (!value || !value.IsMap()) {
      throw std::runtime_error("chain_gamma must be a map");
    }
    return spinach::chain_gamma(
        require_label(value["left"], "chain_gamma.left"),
        require_labels(value["gamma"], "chain_gamma.gamma"),
        require_label(value["right"], "chain_gamma.right"));
  }

  if (op == "expand_massless_chain") {
    if (!value.IsMap() || !value["chain"]) {
      throw std::runtime_error(
          "expand_massless_chain requires chain and chirality");
    }
    const auto side = require_label(value["chirality"], "chirality");
    if (side != "angle" && side != "square") {
      throw std::runtime_error("chirality must be angle or square");
    }
    const auto expr = parse_expression(value["chain"]);
    if (const auto chain = spinach::parse_spinor_chain(expr)) {
      require_null_momentum(chain->left);
      require_null_momentum(chain->right);
      for (const auto &segment : chain->segments) {
        if (segment.kind == spinach::ChainSegmentKind::Slash) {
          require_null_momentum(segment.label);
        }
      }
    }
    return spinach::expand_massless_chain(
        expr, side == "angle" ? spinach::ChainChirality::Angle
                              : spinach::ChainChirality::Square);
  }

  if (op == "trace_massless_slashes") {
    const auto labels = require_labels(value, op);
    for (const auto &label : labels) {
      require_null_momentum(label);
    }
    return spinach::trace_massless_slashes(labels);
  }

  if (op == "to_mandelstam") {
    return spinach::to_mandelstam(parse_expression(value));
  }

  if (op == "add") {
    return parse_sum(value);
  }

  if (op == "mul") {
    return parse_product(value);
  }

  if (op == "pow") {
    return parse_power(value);
  }

  if (op == "neg") {
    return -parse_expression(value);
  }

  if (op == "symbol") {
    return symbol(require_label(value, "symbol"));
  }

  if (op == "number") {
    if (!value || !value.IsScalar()) {
      throw std::runtime_error("number must be a scalar");
    }
    return GiNaC::numeric(value.as<long>());
  }

  throw std::runtime_error("unknown expression operator: " + op);
}

GiNaC::ex ExpressionParser::parse_expression(const YAML::Node &node) {
  if (!node) {
    throw std::runtime_error("missing expression");
  }

  if (node.IsScalar()) {
    return symbol(node.as<std::string>());
  }

  if (node.IsMap()) {
    return parse_expression_map(node);
  }

  throw std::runtime_error(
      "expression must be a scalar symbol or an operator map");
}

std::string format_expression(const GiNaC::ex &expression,
                              OutputFormat output_format) {
  switch (output_format) {
  case OutputFormat::Internal: {
    std::ostringstream out;
    out << expression;
    return out.str();
  }
  case OutputFormat::Latex:
    return spinach::format_latex(expression);
  }
  return "";
}

spinach::KinematicContext parse_kinematics(const YAML::Node &node) {
  if (!node.IsMap()) {
    throw std::runtime_error("kinematics must be a map");
  }
  spinach::KinematicContext context;
  for (const auto &entry : node) {
    const auto key = require_label(entry.first, "kinematics key");
    if (key == "momentum_conservation") {
      if (!entry.second.IsSequence()) {
        throw std::runtime_error(
            "momentum_conservation must be a sequence of label sets");
      }
      for (const auto &group : entry.second) {
        const auto labels = require_labels(group, key);
        const std::set<std::string> unique(labels.begin(), labels.end());
        if (unique.size() != labels.size() || unique.count("") ||
            unique.size() < 2) {
          throw std::runtime_error("each conservation set needs at least two "
                                   "distinct nonempty labels");
        }
        context.assume_momentum_conservation(labels);
      }
    } else if (key == "massless" || key == "massive") {
      for (const auto &label : require_labels(entry.second, key)) {
        if (label.empty() || (key == "massless" && context.is_massive(label)) ||
            (key == "massive" && context.is_massless(label))) {
          throw std::runtime_error("invalid or conflicting mass-shell label: " +
                                   label);
        }
        if (key == "massless") {
          context.assume_massless(label);
        } else {
          context.assume_massive(label);
        }
      }
    } else {
      throw std::runtime_error("unknown kinematics key: " + key);
    }
  }
  return context;
}

int eval_yaml_file(const std::string &input_path, bool simplify,
                   const std::string &format) {
  const auto document = YAML::LoadFile(input_path);
  const auto expression_node = document.IsMap() && document["expression"]
                                   ? document["expression"]
                                   : document;
  const bool has_context = document.IsMap() && document["kinematics"];
  const auto context = has_context ? parse_kinematics(document["kinematics"])
                                   : spinach::KinematicContext{};
  ExpressionParser parser(context);
  auto expression = parser.parse_expression(expression_node);

  const auto yaml_simplify = document.IsMap() && document["simplify"] &&
                             document["simplify"].as<bool>();
  if (simplify || yaml_simplify) {
    expression = has_context ? spinach::simplify_spinor(expression, context)
                             : spinach::simplify_spinor(expression);
  }

  const auto yaml_format = document.IsMap() && document["format"]
                               ? document["format"].as<std::string>()
                               : "internal";
  const auto output_format =
      parse_output_format(format.empty() ? yaml_format : format);

  std::cout << format_expression(expression, output_format) << '\n';
  return 0;
}

} // namespace

int main(int argc, char **argv) {
  CLI::App app{"Spinach symbolic spinor-helicity tools"};
  app.set_version_flag("--version", SPINACH_VERSION);

  std::string input_path;
  std::string format;
  bool simplify = false;

  auto *eval = app.add_subcommand("eval", "Evaluate a YAML expression file");
  eval->add_option("input", input_path, "YAML expression file")
      ->required()
      ->check(CLI::ExistingFile);
  eval->add_flag("-s,--simplify", simplify,
                 "Simplify the parsed spinor expression");
  eval->add_option("-f,--format", format, "Output format")
      ->check(CLI::IsMember({"internal", "latex"}));

  app.require_subcommand(1);

  try {
    CLI11_PARSE(app, argc, argv);
    if (*eval) {
      return eval_yaml_file(input_path, simplify, format);
    }
  } catch (const CLI::ParseError &error) {
    return app.exit(error);
  } catch (const YAML::Exception &error) {
    std::cerr << "YAML error: " << error.what() << '\n';
    return 1;
  } catch (const std::exception &error) {
    std::cerr << "error: " << error.what() << '\n';
    return 1;
  }

  return 0;
}
