#include <spinach/simplify.hpp>

#include <spinach/spinor.hpp>
#include <spinach/symbols.hpp>

namespace spinach {
namespace {

GiNaC::ex simplify_leaf(const GiNaC::ex &expr) {
  const auto parsed = parse_spinor_symbol(expr);
  if (!parsed) {
    return expr;
  }

  const auto &symbol = *parsed;
  if (symbol.kind == SpinorSymbolKind::Chain) {
    // TODO: introduce a real spinor-chain representation with gamma insertions.
    return expr;
  }

  if (symbol.first == symbol.second) {
    return 0;
  }

  if (symbol.first < symbol.second) {
    return expr;
  }

  if (symbol.kind == SpinorSymbolKind::Mandelstam) {
    return sij(symbol.second, symbol.first);
  }

  // Angle and square brackets are antisymmetric. This canonicalization is
  // intentionally label-based until a richer particle/momentum model exists.
  return -make_spinor_symbol(symbol.kind, symbol.second, symbol.first);
}

GiNaC::ex rebuild_container(const GiNaC::ex &expr) {
  GiNaC::exvector simplified;
  simplified.reserve(expr.nops());
  bool changed = false;

  for (std::size_t i = 0; i < expr.nops(); ++i) {
    const auto old_op = expr.op(i);
    const auto new_op = simplify_spinor(old_op);
    changed = changed || !new_op.is_equal(old_op);
    simplified.push_back(new_op);
  }

  if (!changed) {
    return simplify_leaf(expr);
  }

  if (GiNaC::is_a<GiNaC::add>(expr)) {
    GiNaC::ex result = 0;
    for (const auto &term : simplified) {
      result += term;
    }
    return result.expand();
  }

  if (GiNaC::is_a<GiNaC::mul>(expr)) {
    GiNaC::ex result = 1;
    for (const auto &factor : simplified) {
      result *= factor;
    }
    return result.expand();
  }

  if (GiNaC::is_a<GiNaC::power>(expr) && simplified.size() == 2) {
    return GiNaC::pow(simplified[0], simplified[1]);
  }

  return expr;
}

} // namespace

GiNaC::ex simplify_spinor(const GiNaC::ex &expr) {
  // TODO: Schouten identities.
  // TODO: momentum-conservation systems.
  // TODO: complete spinor-chain canonicalization.
  // TODO: massive spinors.
  // TODO: dimensional-regularization compatibility.
  // TODO: expression-wide canonicalization beyond local bracket ordering.
  if (expr.nops() == 0) {
    return simplify_leaf(expr);
  }
  return rebuild_container(expr);
}

GiNaC::ex to_mandelstam(const GiNaC::ex &expr) {
  return rebuild_to_mandelstam(expr);
}

} // namespace spinach
