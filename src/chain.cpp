#include <spinach/chain.hpp>

#include <spinach/spinor.hpp>
#include <spinach/symbols.hpp>

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace spinach {
namespace {

constexpr char kEndpointSep = '>';
constexpr char kSegmentSep = ';';
constexpr char kPayloadSep = '@';

std::string encode_segment(const ChainSegment &segment) {
  switch (segment.kind) {
  case ChainSegmentKind::Slash:
    return "S:" + segment.label;
  case ChainSegmentKind::Gamma:
    return "G:" + segment.label;
  }
  return "";
}

std::optional<ChainSegment> decode_segment(const std::string &encoded) {
  if (encoded.size() < 3 || encoded[1] != ':') {
    return std::nullopt;
  }
  if (encoded[0] == 'S') {
    return ChainSegment{ChainSegmentKind::Slash, encoded.substr(2)};
  }
  if (encoded[0] == 'G') {
    return ChainSegment{ChainSegmentKind::Gamma, encoded.substr(2)};
  }
  return std::nullopt;
}

std::string encode_chain_payload(const SpinorChain &chain) {
  std::ostringstream payload;
  payload << chain.left << kEndpointSep << chain.right;
  if (chain.segments.empty()) {
    return payload.str();
  }

  payload << kPayloadSep;
  for (std::size_t idx = 0; idx < chain.segments.size(); ++idx) {
    if (idx != 0) {
      payload << kSegmentSep;
    }
    payload << encode_segment(chain.segments[idx]);
  }
  return payload.str();
}

std::optional<SpinorChain> decode_legacy_payload(const std::string &encoded) {
  SpinorChain chain;
  std::stringstream stream(encoded);
  std::string label;
  while (std::getline(stream, label, '|')) {
    if (label.empty()) {
      continue;
    }
    if (chain.left.empty()) {
      chain.left = label;
      continue;
    }
    if (chain.right.empty()) {
      chain.right = label;
      continue;
    }
    chain.segments.push_back({ChainSegmentKind::Slash, chain.right});
    chain.right = label;
  }

  if (chain.left.empty() || chain.right.empty()) {
    return std::nullopt;
  }
  return chain;
}

std::optional<SpinorChain> decode_structured_payload(const std::string &encoded) {
  const auto endpoint_sep = encoded.find(kEndpointSep);
  if (endpoint_sep == std::string::npos) {
    return std::nullopt;
  }

  SpinorChain chain;
  chain.left = encoded.substr(0, endpoint_sep);
  const auto payload_sep = encoded.find(kPayloadSep, endpoint_sep + 1);
  if (payload_sep == std::string::npos) {
    chain.right = encoded.substr(endpoint_sep + 1);
    return chain;
  }

  chain.right = encoded.substr(endpoint_sep + 1, payload_sep - endpoint_sep - 1);
  std::stringstream stream(encoded.substr(payload_sep + 1));
  std::string segment;
  while (std::getline(stream, segment, kSegmentSep)) {
    if (segment.empty()) {
      continue;
    }
    const auto decoded = decode_segment(segment);
    if (!decoded) {
      return std::nullopt;
    }
    chain.segments.push_back(*decoded);
  }
  return chain;
}

std::optional<SpinorChain> decode_chain_payload(const std::string &encoded) {
  if (encoded.find(kEndpointSep) != std::string::npos) {
    return decode_structured_payload(encoded);
  }
  if (encoded.find('|') != std::string::npos) {
    return decode_legacy_payload(encoded);
  }
  return std::nullopt;
}

GiNaC::ex alternating_brackets(const std::vector<std::string> &labels,
                               ChainChirality left) {
  GiNaC::ex result = 1;
  bool angle = left == ChainChirality::Angle;
  for (std::size_t i = 1; i < labels.size(); ++i) {
    const auto &a = labels[i - 1];
    const auto &b = labels[i];
    if (a == b) {
      return 0;
    }
    result *= angle ? spa(a, b) : spb(a, b);
    angle = !angle;
  }
  return result;
}

} // namespace

GiNaC::ex make_spinor_chain(const SpinorChain &chain) {
  return make_spinor_symbol(SpinorSymbolKind::Chain, encode_chain_payload(chain),
                            "");
}

std::optional<SpinorChain> parse_spinor_chain(const GiNaC::ex &expr) {
  const auto parsed = parse_spinor_symbol(expr);
  if (!parsed || parsed->kind != SpinorSymbolKind::Chain) {
    return std::nullopt;
  }
  return decode_chain_payload(parsed->first);
}

GiNaC::ex chain(const std::string &left, const std::string &right) {
  return make_spinor_chain(SpinorChain{left, right, {}});
}

GiNaC::ex chain_slash(const std::string &left, const std::string &momentum,
                       const std::string &right) {
  return make_spinor_chain(
      SpinorChain{left, right, {{ChainSegmentKind::Slash, momentum}}});
}

GiNaC::ex chain_gamma(const std::string &left,
                    const std::vector<std::string> &gamma_indices,
                    const std::string &right) {
  SpinorChain result{left, right, {}};
  result.segments.reserve(gamma_indices.size());
  for (const auto &index : gamma_indices) {
    result.segments.push_back({ChainSegmentKind::Gamma, index});
  }
  return make_spinor_chain(result);
}

GiNaC::ex canonicalize_spinor_chain(const GiNaC::ex &expr) {
  const auto parsed = parse_spinor_chain(expr);
  if (!parsed) {
    return expr;
  }

  SpinorChain chain = *parsed;
  if (!chain.segments.empty() || chain.left.empty() || chain.right.empty()) {
    return make_spinor_chain(chain);
  }
  if (chain.left == chain.right) {
    return 0;
  }
  if (chain.left > chain.right) {
    std::swap(chain.left, chain.right);
    return -make_spinor_chain(chain);
  }
  return make_spinor_chain(chain);
}

GiNaC::ex expand_massless_chain(const GiNaC::ex &expr, ChainChirality left) {
  const auto chain = parse_spinor_chain(expr);
  if (!chain || chain->left.empty() || chain->right.empty()) {
    throw std::invalid_argument(
        "expected a spinor chain with two labeled endpoints");
  }
  std::vector<std::string> labels{chain->left};
  for (const auto &segment : chain->segments) {
    if (segment.kind != ChainSegmentKind::Slash || segment.label.empty()) {
      throw std::invalid_argument(
          "massless expansion requires labeled slash insertions");
    }
    labels.push_back(segment.label);
  }
  labels.push_back(chain->right);
  return alternating_brackets(labels, left);
}

GiNaC::ex trace_massless_slashes(const std::vector<std::string> &momenta) {
  if (momenta.empty()) {
    return 4;
  }
  if (std::any_of(momenta.begin(), momenta.end(),
                  [](const std::string &label) { return label.empty(); })) {
    throw std::invalid_argument(
        "expected a nonempty label for each momentum slash");
  }
  if (momenta.size() % 2 != 0) {
    return 0;
  }
  auto cycle = momenta;
  cycle.push_back(momenta.front());
  return alternating_brackets(cycle, ChainChirality::Angle) +
         alternating_brackets(cycle, ChainChirality::Square);
}

} // namespace spinach
