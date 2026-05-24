#include <spinach/spinor.hpp>

#include <spinach/chain.hpp>
#include <spinach/symbols.hpp>

namespace spinach {
namespace {

std::string label_of(const GiNaC::symbol &symbol) { return symbol.get_name(); }

} // namespace

GiNaC::ex spa(const std::string &i, const std::string &j) {
  return make_spinor_symbol(SpinorSymbolKind::Angle, i, j);
}

GiNaC::ex spa(const GiNaC::symbol &i, const GiNaC::symbol &j) {
  return spa(label_of(i), label_of(j));
}

GiNaC::ex spb(const std::string &i, const std::string &j) {
  return make_spinor_symbol(SpinorSymbolKind::Square, i, j);
}

GiNaC::ex spb(const GiNaC::symbol &i, const GiNaC::symbol &j) {
  return spb(label_of(i), label_of(j));
}

GiNaC::ex sij(const std::string &i, const std::string &j) {
  return make_spinor_symbol(SpinorSymbolKind::Mandelstam, i, j);
}

GiNaC::ex sij(const GiNaC::symbol &i, const GiNaC::symbol &j) {
  return sij(label_of(i), label_of(j));
}

GiNaC::ex spinor_chain(const std::vector<std::string> &labels) {
  if (labels.empty()) {
    return make_spinor_chain(SpinorChain{"", "", {}});
  }
  if (labels.size() == 1) {
    return make_spinor_chain(SpinorChain{labels[0], labels[0], {}});
  }

  SpinorChain chain{labels.front(), labels.back(), {}};
  chain.segments.reserve(labels.size() > 2 ? labels.size() - 2 : 0);
  for (std::size_t idx = 1; idx + 1 < labels.size(); ++idx) {
    chain.segments.push_back({ChainSegmentKind::Slash, labels[idx]});
  }
  return make_spinor_chain(chain);
}

} // namespace spinach
