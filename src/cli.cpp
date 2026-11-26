#include <CLI/CLI.hpp>
#include <ginac/ginac.h>
#include <spinach/spinach.hpp>
#include <yaml-cpp/yaml.h>

#include <exception>
#include <iostream>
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

GiNaC::ex parse_expression(const YAML::Node &node);

struct DotOperand {
  bool is_momentum;
  std::string momentum;
  GiNaC::ex vector;
};

DotOperand parse_dot_operand(const YAML::Node &node,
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

GiNaC::ex parse_dot_product(const YAML::Node &node) {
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

GiNaC::ex parse_sum(const YAML::Node &node) {
  if (!node || !node.IsSequence()) {
    throw std::runtime_error("add must be a sequence of expressions");
  }

  GiNaC::ex result = 0;
  for (const auto &term : node) {
    result += parse_expression(term);
  }
  return result;
}

GiNaC::ex parse_product(const YAML::Node &node) {
  if (!node || !node.IsSequence()) {
    throw std::runtime_error("mul must be a sequence of expressions");
  }

  GiNaC::ex result = 1;
  for (const auto &factor : node) {
    result *= parse_expression(factor);
  }
  return result;
}

GiNaC::ex parse_power(const YAML::Node &node) {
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

GiNaC::ex parse_expression_map(const YAML::Node &node) {
  if (node.size() != 1) {
    throw std::runtime_error(
        "expression maps must contain exactly one operator");
  }

  const auto entry = *node.begin();
  const auto op = entry.first.as<std::string>();
  const auto value = entry.second;

  if (op == "spa") {
    const auto [first, second] = require_label_pair(value, "spa");
    return spinach::spa(first, second);
  }

  if (op == "spb") {
    const auto [first, second] = require_label_pair(value, "spb");
    return spinach::spb(first, second);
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
    return GiNaC::symbol(require_label(value, "symbol"));
  }

  if (op == "number") {
    if (!value || !value.IsScalar()) {
      throw std::runtime_error("number must be a scalar");
    }
    return GiNaC::numeric(value.as<long>());
  }

  throw std::runtime_error("unknown expression operator: " + op);
}

GiNaC::ex parse_expression(const YAML::Node &node) {
  if (!node) {
    throw std::runtime_error("missing expression");
  }

  if (node.IsScalar()) {
    return GiNaC::symbol(node.as<std::string>());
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

int eval_yaml_file(const std::string &input_path, bool simplify,
                   const std::string &format) {
  const auto document = YAML::LoadFile(input_path);
  const auto expression_node = document.IsMap() && document["expression"]
                                   ? document["expression"]
                                   : document;
  auto expression = parse_expression(expression_node);

  const auto yaml_simplify = document.IsMap() && document["simplify"] &&
                             document["simplify"].as<bool>();
  if (simplify || yaml_simplify) {
    expression = spinach::simplify_spinor(expression);
  }

  const auto yaml_format = document.IsMap() && document["format"]
                               ? document["format"].as<std::string>()
                               : "";
  const auto output_format =
      parse_output_format(yaml_format.empty() ? format : yaml_format);

  std::cout << format_expression(expression, output_format) << '\n';
  return 0;
}

} // namespace

int main(int argc, char **argv) {
  CLI::App app{"Spinach symbolic spinor-helicity tools"};
  app.set_version_flag("--version", SPINACH_VERSION);

  std::string input_path;
  std::string format = "internal";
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
