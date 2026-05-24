#include <spinach/chain.hpp>

#include <spinach/symbols.hpp>

#include <algorithm>
#include <sstream>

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

void remove_empty_segments(SpinorChain &chain) {
  chain.segments.erase(
      std::remove_if(chain.segments.begin(), chain.segments.end(),
                     [](const ChainSegment &segment) { return segment.label.empty(); }),
      chain.segments.end());
}

int sort_gamma_run(std::vector<ChainSegment>::iterator begin,
                   std::vector<ChainSegment>::iterator end) {
  int sign = 1;
  for (auto it = begin; it != end; ++it) {
    for (auto next = std::next(it); next != end; ++next) {
      if (next->label < it->label) {
        std::swap(*it, *next);
        sign = -sign;
      }
    }
  }
  return sign;
}

int canonicalize_chain_structure(SpinorChain &chain) {
  remove_empty_segments(chain);

  int sign = 1;
  if (chain.left > chain.right) {
    std::swap(chain.left, chain.right);
    std::reverse(chain.segments.begin(), chain.segments.end());
    sign = -1;
  }

  for (std::size_t idx = 0; idx < chain.segments.size();) {
    if (chain.segments[idx].kind != ChainSegmentKind::Gamma) {
      ++idx;
      continue;
    }
    const auto run_begin =
        chain.segments.begin() + static_cast<std::ptrdiff_t>(idx);
    auto run_end = run_begin;
    while (run_end != chain.segments.end() &&
           run_end->kind == ChainSegmentKind::Gamma) {
      ++run_end;
    }
    sign *= sort_gamma_run(run_begin, run_end);
    idx = static_cast<std::size_t>(run_end - chain.segments.begin());
  }

  return sign;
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
  const int sign = canonicalize_chain_structure(chain);
  GiNaC::ex normalized = make_spinor_chain(chain);
  if (sign < 0) {
    normalized = -normalized;
  }
  return normalized;
}

} // namespace spinach
