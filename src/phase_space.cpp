#include <spinach/phase_space.hpp>

#include <spinach/symbols.hpp>

#include <stdexcept>

namespace spinach {
namespace {

using GiNaC::numeric;
using Spinor = std::array<numeric, 2>;
using Matrix = std::array<Spinor, 2>;

numeric determinant(const Spinor &a, const Spinor &b) {
  return a[0] * b[1] - a[1] * b[0];
}

// Comparing squared moduli avoids a floating square root on exact input.
numeric norm_squared(const numeric &z) {
  return z.real() * z.real() + z.imag() * z.imag();
}

numeric squared_bound(const numeric &tolerance) {
  if (!tolerance.is_real() || tolerance.is_negative())
    throw std::invalid_argument("Expected a nonnegative real tolerance");
  return tolerance * tolerance;
}

const MasslessSpinors &leg(const PhaseSpace &point, const std::string &label) {
  const auto it = point.find(label);
  if (it == point.end())
    throw std::invalid_argument("Missing spinors for " + label);
  return it->second;
}

numeric evaluate(const GiNaC::ex &e, const PhaseSpace &point) {
  if (GiNaC::is_a<numeric>(e))
    return GiNaC::ex_to<numeric>(e);
  if (const auto symbol = parse_spinor_symbol(e)) {
    if (!e.is_equal(
            make_spinor_symbol(symbol->kind, symbol->first, symbol->second)))
      throw std::invalid_argument("Expected an interned Spinach symbol");
    const auto &a = leg(point, symbol->first);
    const auto &b = leg(point, symbol->second);
    switch (symbol->kind) {
    case SpinorSymbolKind::Angle:
      return determinant(a.angle, b.angle);
    case SpinorSymbolKind::Square:
      return determinant(b.square, a.square);
    case SpinorSymbolKind::Mandelstam:
      return determinant(a.angle, b.angle) * determinant(a.square, b.square);
    default:
      break;
    }
  }
  const bool sum = GiNaC::is_a<GiNaC::add>(e);
  if (sum || GiNaC::is_a<GiNaC::mul>(e)) {
    numeric result(sum ? 0 : 1);
    for (std::size_t i = 0; i < e.nops(); ++i) {
      const auto term = evaluate(e.op(i), point);
      result = sum ? result + term : result * term;
    }
    return result;
  }
  if (GiNaC::is_a<GiNaC::power>(e) && GiNaC::is_a<numeric>(e.op(1)) &&
      GiNaC::ex_to<numeric>(e.op(1)).is_integer()) {
    const auto base = evaluate(e.op(0), point);
    const auto exponent = GiNaC::ex_to<numeric>(e.op(1));
    if (base.is_zero() && exponent.is_negative())
      throw std::domain_error("Vanishing massless denominator");
    return base.power(exponent);
  }
  throw std::invalid_argument("Expected a rational massless expression");
}

} // namespace

MasslessSpinors massless_spinors(const numeric &energy, const numeric &px,
                                 const numeric &py, const numeric &pz,
                                 const numeric &tolerance) {
  const Matrix p{
      {{energy + pz, px - GiNaC::I * py}, {px + GiNaC::I * py, energy - pz}}};
  if (norm_squared(determinant(p[0], p[1])) > squared_bound(tolerance))
    throw std::invalid_argument("Momentum is off shell");

  std::size_t row = 0, col = 0;
  for (std::size_t i = 0; i < 2; ++i)
    for (std::size_t j = 0; j < 2; ++j)
      if (norm_squared(p[i][j]) > norm_squared(p[row][col])) {
        row = i;
        col = j;
      }
  const auto &pivot = p[row][col];
  if (pivot.is_zero())
    throw std::invalid_argument("Cannot factor the zero momentum");
  return {{p[0][col], p[1][col]}, {p[row][0] / pivot, p[row][1] / pivot}};
}

bool conserves_momentum(const PhaseSpace &point, const numeric &tolerance) {
  const auto bound = squared_bound(tolerance);
  Matrix total{};
  for (const auto &entry : point) {
    const auto &spinors = entry.second;
    for (std::size_t i = 0; i < 2; ++i)
      for (std::size_t j = 0; j < 2; ++j)
        total[i][j] += spinors.angle[i] * spinors.square[j];
  }
  for (const auto &row : total)
    for (const auto &component : row)
      if (norm_squared(component) > bound)
        return false;
  return true;
}

PhaseSpace approximate_phase_space(const PhaseSpace &point) {
  auto result = point;
  for (auto &entry : result) {
    auto &spinors = entry.second;
    for (auto *spinor : {&spinors.angle, &spinors.square})
      for (auto &component : *spinor)
        component = GiNaC::ex_to<numeric>(component.evalf());
  }
  return result;
}

numeric evaluate_massless(const GiNaC::ex &expression, const PhaseSpace &point,
                          const std::vector<GiNaC::ex> &nonzero) {
  for (const auto &guard : nonzero)
    if (evaluate(guard, point).is_zero())
      throw std::domain_error("Violated nonzero assumption");
  return evaluate(expression, point);
}

} // namespace spinach
