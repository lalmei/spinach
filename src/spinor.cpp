#include <spinach/spinor.hpp>

#include <spinach/symbols.hpp>

#include <sstream>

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
  std::ostringstream first;
  for (std::size_t idx = 0; idx < labels.size(); ++idx) {
    if (idx != 0) {
      first << "|";
    }
    first << labels[idx];
  }
  return make_spinor_symbol(SpinorSymbolKind::Chain, first.str(), "");
}

} // namespace spinach
