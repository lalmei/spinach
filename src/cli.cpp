#include <CLI/CLI.hpp>
#include <ginac/ginac.h>
#include <spinach/spinach.hpp>
#include <yaml-cpp/yaml.h>

#include <exception>
#include <iomanip>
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
    try {
      return GiNaC::numeric(value.as<long>());
    } catch (const YAML::BadConversion &) {
      return spinach::parse_rational(value.as<std::string>());
    }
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

std::string json_string(const std::string &value) {
  std::ostringstream out;
  out << '"';
  for (unsigned char c : value) {
    switch (c) {
    case '"':
      out << "\\\"";
      break;
    case '\\':
      out << "\\\\";
      break;
    default:
      if (c < 0x20 || c == 0x7f)
        out << "\\u00" << std::hex << std::setw(2) << std::setfill('0')
            << static_cast<unsigned>(c) << std::dec;
      else
        out << static_cast<char>(c);
    }
  }
  out << '"';
  return out.str();
}

void print_string_array(const std::vector<std::string> &values) {
  std::cout << '[';
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i)
      std::cout << ',';
    std::cout << json_string(values[i]);
  }
  std::cout << ']';
}

// Normalize YAML shorthand only for source trees. Claims use the canonical
// codec verbatim, so a hidden cancelled denominator cannot enter a proof.
std::string node_as_json(const YAML::Node &node, bool source = false,
                         unsigned depth = 0) {
  if (depth > 260)
    throw std::runtime_error("expression nesting too deep");
  if (source && node.IsMap() && node.size() == 1) {
    if (const auto neg = node["neg"])
      return R"({"mul":[{"number":"-1"},)" +
             node_as_json(neg, true, depth + 1) + "]}";
    if (const auto power = node["pow"]; power && power.IsMap() &&
                                        power.size() == 2 && power["base"] &&
                                        power["exponent"])
      return R"({"pow":[)" + node_as_json(power["base"], true, depth + 1) +
             "," + node_as_json(power["exponent"], true, depth + 1) + "]}";
  }
  if (node.IsScalar())
    return json_string(node.as<std::string>());
  if (node.IsSequence()) {
    std::string result = "[";
    for (std::size_t i = 0; i < node.size(); ++i) {
      if (i)
        result += ',';
      result += node_as_json(node[i], source, depth + 1);
    }
    return result + ']';
  }
  if (node.IsMap()) {
    std::string result = "{";
    bool first = true;
    for (const auto &entry : node) {
      if (!first)
        result += ',';
      first = false;
      result += json_string(entry.first.as<std::string>()) + ':' +
                node_as_json(entry.second, source, depth + 1);
    }
    return result + '}';
  }
  throw std::runtime_error("missing JSON value");
}

spinach::KinematicContext parse_kinematics(const YAML::Node &node);

// yaml-cpp's keyed lookup returns just the first occurrence. Never let
// a second declaration hide a guard, expression or conservation set.
void check_input_keys(const YAML::Node &node,
                      const std::set<std::string> &allowed) {
  if (!node.IsMap())
    throw std::runtime_error("expected a search input mapping");
  std::set<std::string> seen;
  for (const auto &entry : node) {
    const auto key = require_label(entry.first, "search key");
    if (!allowed.count(key) || !seen.insert(key).second)
      throw std::runtime_error("unknown or repeated search key: " + key);
  }
}

spinach::Amplitude load_search_input(const std::string &path) {
  const auto document = YAML::LoadFile(path);
  spinach::Amplitude input;
  if (document["expression"])
    check_input_keys(document, {"expression", "kinematics", "nonzero", "format",
                                "simplify"});
  if (document["kinematics"]) {
    check_input_keys(document["kinematics"],
                     {"massless", "massive", "momentum_conservation"});
    input.context = parse_kinematics(document["kinematics"]);
    if (!input.context.massive_labels().empty())
      throw std::runtime_error("search input cannot declare massive momenta");
  }
  const auto parse = [&](const YAML::Node &node) {
    return spinach::decode_expression(node_as_json(node, true), &input.nonzero);
  };
  input.expression =
      parse(document["expression"] ? document["expression"] : document);
  if (const auto guards = document["nonzero"]) {
    if (!guards.IsSequence())
      throw std::runtime_error("nonzero must be a sequence of expressions");
    for (const auto &guard : guards) {
      const auto value = parse(guard);
      input.nonzero.push_back(value);
    }
  }
  return input;
}

int search_yaml_file(const std::string &path,
                     const spinach::SearchOptions &options) {
  auto input = load_search_input(path);
  const auto result = spinach::simplify_amplitude(input, options);
  const auto &proof = result.proof;
  const auto score = spinach::amplitude_score(result.expression);
  std::cout << "{\"expression\":"
            << spinach::encode_expression(result.expression)
            << ",\"proof\":{\"source\":" << json_string(proof.source)
            << ",\"endpoint\":" << json_string(proof.endpoint)
            << ",\"nonzero\":";
  print_string_array(proof.nonzero);
  std::cout << ",\"steps\":[";
  for (std::size_t i = 0; i < proof.steps.size(); ++i) {
    const auto &step = proof.steps[i];
    if (i)
      std::cout << ',';
    std::cout << "{\"rule\":" << json_string(step.rule)
              << ",\"before\":" << json_string(step.before)
              << ",\"after\":" << json_string(step.after)
              << ",\"term\":" << json_string(step.term) << ",\"labels\":";
    print_string_array(step.labels);
    std::cout << ",\"conserved\":";
    print_string_array(step.conserved);
    std::cout << '}';
  }
  std::cout << "]},\"termination\":" << json_string(result.termination)
            << ",\"states\":" << result.states
            << ",\"candidates\":" << result.candidates << ",\"initial_terms\":"
            << spinach::amplitude_score(input.expression).terms
            << ",\"final_terms\":" << score.terms
            << ",\"nodes\":" << score.nodes << "}\n";
  return 0;
}

std::vector<std::string> yaml_strings(const YAML::Node &node,
                                      const std::string &where) {
  if (!node || !node.IsSequence())
    throw std::runtime_error(where + " must be an array");
  std::vector<std::string> result;
  for (const auto &item : node)
    result.push_back(require_label(item, where));
  return result;
}

void require_fields(const YAML::Node &node,
                    const std::set<std::string> &expected,
                    const std::string &where) {
  if (!node.IsMap())
    throw std::runtime_error(where + " must be an object");
  std::set<std::string> actual;
  for (const auto &entry : node)
    actual.insert(entry.first.as<std::string>());
  if (actual != expected || node.size() != expected.size())
    throw std::runtime_error(where + " has invalid fields");
}

spinach::RewriteStep parse_step(const YAML::Node &node) {
  require_fields(node,
                 {"rule", "before", "after", "term", "labels", "conserved"},
                 "proof step");
  spinach::RewriteStep step;
  step.rule = require_label(node["rule"], "step.rule");
  step.before = require_label(node["before"], "step.before");
  step.after = require_label(node["after"], "step.after");
  step.term = require_label(node["term"], "step.term");
  step.labels = yaml_strings(node["labels"], "step.labels");
  step.conserved = yaml_strings(node["conserved"], "step.conserved");
  return step;
}

int verify_json_file(const std::string &input_path,
                     const std::string &proof_path) {
  auto input = load_search_input(input_path);
  const auto document = YAML::LoadFile(proof_path);
  const auto expression_node = document["expression"];
  if (!expression_node)
    throw std::runtime_error("proof is missing expression");
  const auto expression_text = node_as_json(expression_node);
  const auto output = spinach::decode_expression(expression_text);
  if (expression_text != spinach::encode_expression(output))
    throw std::runtime_error("proof expression is not canonically encoded");
  const auto p = document["proof"];
  require_fields(document,
                 {"expression", "proof", "termination", "states", "candidates",
                  "initial_terms", "final_terms", "nodes"},
                 "proof document");
  require_fields(p, {"source", "endpoint", "nonzero", "steps"}, "proof");
  spinach::Derivation derivation;
  derivation.source = require_label(p["source"], "proof.source");
  derivation.endpoint = require_label(p["endpoint"], "proof.endpoint");
  derivation.nonzero = yaml_strings(p["nonzero"], "proof.nonzero");
  if (!p["steps"].IsSequence())
    throw std::runtime_error("proof.steps must be an array");
  for (const auto &step : p["steps"])
    derivation.steps.push_back(parse_step(step));
  const auto score = spinach::amplitude_score(output);
  if (document["initial_terms"].as<std::size_t>() !=
          spinach::amplitude_score(input.expression).terms ||
      document["final_terms"].as<std::size_t>() != score.terms ||
      document["nodes"].as<std::size_t>() != score.nodes ||
      !spinach::verify_derivation(input, output, derivation)) {
    std::cerr << "verification failed\n";
    return 1;
  }
  std::cout << "verified\n";
  return 0;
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
  spinach::SearchOptions options;
  std::string proof_path;

  auto *eval = app.add_subcommand("eval", "Evaluate a YAML expression file");
  eval->add_option("input", input_path, "YAML expression file")
      ->required()
      ->check(CLI::ExistingFile);
  eval->add_flag("-s,--simplify", simplify,
                 "Simplify the parsed spinor expression");
  eval->add_option("-f,--format", format, "Output format")
      ->check(CLI::IsMember({"internal", "latex"}));

  auto *search = app.add_subcommand(
      "search", "Search and prove a massless amplitude reduction");
  search->add_option("input", input_path, "YAML expression file")
      ->required()
      ->check(CLI::ExistingFile);
  search->add_flag("--explore", options.explore,
                   "Explore bounded non-improving rewrites");
  search->add_option("--budget", options.max_candidates,
                     "Maximum candidate rewrites");
  search->add_option("--depth", options.max_depth, "Maximum rewrite depth");
  search->add_option("--growth", options.max_growth, "Maximum term growth");
  search->add_option("--seed", options.seed, "Exploration tie-breaking seed");

  auto *verify =
      app.add_subcommand("verify", "Verify a search proof against its input");
  verify->add_option("input", input_path, "Trusted YAML expression file")
      ->required()
      ->check(CLI::ExistingFile);
  verify->add_option("proof", proof_path, "JSON output from spinach search")
      ->required()
      ->check(CLI::ExistingFile);

  app.require_subcommand(1);

  try {
    CLI11_PARSE(app, argc, argv);
    if (*eval) {
      return eval_yaml_file(input_path, simplify, format);
    }
    if (*search) {
      return search_yaml_file(input_path, options);
    }
    if (*verify) {
      return verify_json_file(input_path, proof_path);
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
