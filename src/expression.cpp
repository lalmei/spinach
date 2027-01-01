#include <spinach/expression.hpp>

#include <spinach/spinor.hpp>
#include <spinach/symbols.hpp>

#include <algorithm>
#include <charconv>
#include <sstream>
#include <stdexcept>

namespace spinach {
namespace {

constexpr unsigned max_depth = 128;
constexpr std::size_t max_number_size = 4096;
constexpr int max_power = 1024;

void check_depth(unsigned depth) {
  if (depth > max_depth)
    throw std::invalid_argument("expression nesting exceeds 128");
}

int exponent(const GiNaC::ex &value) {
  if (!GiNaC::is_a<GiNaC::numeric>(value))
    throw std::invalid_argument("expected a numeric exponent");
  const auto &n = GiNaC::ex_to<GiNaC::numeric>(value);
  if (!n.is_integer() || n < -max_power || n > max_power)
    throw std::invalid_argument("expected an integer exponent in [-1024,1024]");
  return n.to_int();
}

std::string quote(const std::string &label) {
  std::string result = "\"";
  for (unsigned char c : label) {
    if (c < 0x20 || c == 0x7f) {
      constexpr char hex[] = "0123456789abcdef";
      result += "\\u00";
      result += hex[c >> 4];
      result += hex[c & 15];
    } else {
      if (c == '"' || c == '\\')
        result += '\\';
      result += c;
    }
  }
  return result + '"';
}

std::string number_text(const GiNaC::numeric &number) {
  if (!number.is_rational())
    throw std::invalid_argument("expected a real rational coefficient");
  // Avoid formatting arbitrarily large integers after a power was folded.
  constexpr int max_bits = 4 * max_number_size;
  if (number.numer().int_length() > max_bits ||
      number.denom().int_length() > max_bits)
    throw std::invalid_argument("rational literal exceeds 4096 bytes");
  std::ostringstream out;
  out << number;
  const auto value = out.str();
  if (value.size() > max_number_size)
    throw std::invalid_argument("rational literal exceeds 4096 bytes");
  return "{\"number\":\"" + value + "\"}";
}

std::string atom_text(const GiNaC::ex &x) {
  const auto s = parse_spinor_symbol(x);
  // Names alone do not identify GiNaC symbols. Reject a user symbol whose
  // name resembles one of our atoms instead of aliasing it on round trip.
  if (!s || !x.is_equal(make_spinor_symbol(s->kind, s->first, s->second)))
    throw std::invalid_argument("expected an interned Spinach symbol");
  std::string op;
  switch (s->kind) {
  case SpinorSymbolKind::Angle:
    op = "spa";
    break;
  case SpinorSymbolKind::Square:
    op = "spb";
    break;
  case SpinorSymbolKind::Mandelstam:
    op = "sij";
    break;
  default:
    throw std::invalid_argument("unsupported spinor symbol");
  }
  return "{\"" + op + "\":[" + quote(s->first) + "," + quote(s->second) + "]}";
}

std::string join(std::string result, std::vector<std::string> &args) {
  std::sort(args.begin(), args.end());
  for (std::size_t i = 0; i < args.size(); ++i) {
    if (i)
      result += ',';
    result += args[i];
  }
  return result + "]}";
}

struct Product {
  GiNaC::numeric coefficient{1};
  std::vector<std::string> factors;

  std::string render(bool flip = false) {
    const auto n = flip ? -coefficient : coefficient;
    if (factors.empty())
      return number_text(n);
    if (n != 1)
      factors.push_back(number_text(n));
    if (factors.size() == 1)
      return std::move(factors.front());
    return join("{\"mul\":[", factors);
  }
};

Product product(const GiNaC::ex &x, unsigned depth);

std::string sum_text(const GiNaC::ex &x, unsigned depth, bool *flip = nullptr) {
  check_depth(depth);
  std::vector<Product> terms;
  terms.reserve(x.nops());
  for (const auto &term : x)
    terms.push_back(product(term, depth + 1));
  if (flip) {
    // GiNaC may extract -1 from a sum inside a product or power, according
    // to process-dependent symbol ordering. Orient this factor so the first
    // monomial in stable order has a positive coefficient.
    for (auto &term : terms)
      std::sort(term.factors.begin(), term.factors.end());
    const auto first = std::min_element(terms.begin(), terms.end(),
                                        [](const Product &a, const Product &b) {
                                          return a.factors < b.factors;
                                        });
    *flip = first->coefficient.is_negative();
  }
  std::vector<std::string> args;
  args.reserve(terms.size());
  for (auto &term : terms)
    args.push_back(term.render(flip && *flip));
  return join("{\"add\":[", args);
}

Product product(const GiNaC::ex &x, unsigned depth) {
  check_depth(depth);
  Product result;
  const bool mul = GiNaC::is_a<GiNaC::mul>(x);
  // Reserve space for a possible sign even when GiNaC elided the product.
  const unsigned factor_depth = depth + 1;
  check_depth(factor_depth);
  for (std::size_t i = 0; i < (mul ? x.nops() : 1); ++i) {
    const auto arg = mul ? x.op(i) : x;
    if (GiNaC::is_a<GiNaC::numeric>(arg)) {
      const auto &number = GiNaC::ex_to<GiNaC::numeric>(arg);
      if (!number.is_rational())
        throw std::invalid_argument("expected a real rational coefficient");
      result.coefficient *= number;
      continue;
    }
    const bool power = GiNaC::is_a<GiNaC::power>(arg);
    const int n = power ? exponent(arg.op(1)) : 1;
    const auto base = power ? arg.op(0) : arg;
    check_depth(factor_depth + power);
    bool flip = false;
    auto text = GiNaC::is_a<GiNaC::add>(base)
                    ? sum_text(base, factor_depth + power, &flip)
                    : atom_text(base);
    if (flip && n % 2)
      result.coefficient = -result.coefficient;
    if (power)
      text = "{\"pow\":[" + text + "," + number_text(n) + "]}";
    result.factors.push_back(std::move(text));
  }
  return result;
}

// Parse just the emitted tree grammar. Do not invoke a general expression
// evaluator or turn arbitrary names into new GiNaC symbols.
struct Reader {
  std::string_view rest;
  std::vector<GiNaC::ex> bases;

  bool take(char token) {
    while (!rest.empty() && std::string_view(" \r\n\t").find(rest.front()) !=
                                std::string_view::npos)
      rest.remove_prefix(1);
    if (rest.empty() || rest.front() != token)
      return false;
    rest.remove_prefix(1);
    return true;
  }

  void expect(char token) {
    if (!take(token))
      throw std::invalid_argument(std::string("expected '") + token + "'");
  }

  std::string scalar() {
    expect('"');
    std::string result;
    while (!rest.empty()) {
      char c = rest.front();
      rest.remove_prefix(1);
      if (c == '"')
        return result;
      if (static_cast<unsigned char>(c) < 0x20)
        throw std::invalid_argument("unescaped control character");
      if (c == '\\') {
        if (rest.substr(0, 3) == "u00" && rest.size() >= 5) {
          unsigned code;
          const auto end = rest.data() + 5;
          const auto parsed = std::from_chars(rest.data() + 3, end, code, 16);
          if (parsed.ec != std::errc{} || parsed.ptr != end || code > 0x7f)
            throw std::invalid_argument("invalid ASCII escape");
          c = static_cast<char>(code);
          rest.remove_prefix(5);
        } else {
          if (rest.empty() || (rest.front() != '"' && rest.front() != '\\'))
            throw std::invalid_argument("invalid string escape");
          c = rest.front();
          rest.remove_prefix(1);
        }
      }
      result += c;
    }
    throw std::invalid_argument("unterminated string");
  }

  GiNaC::ex expression(unsigned depth) {
    check_depth(depth);
    expect('{');
    const auto op = scalar();
    expect(':');
    GiNaC::ex result;
    if (op == "number") {
      result = parse_rational(scalar());
    } else {
      expect('[');
      if (op == "spa" || op == "spb" || op == "sij") {
        const auto a = scalar();
        expect(',');
        const auto b = scalar();
        result = op == "spa" ? spa(a, b) : op == "spb" ? spb(a, b) : sij(a, b);
      } else if (op == "pow") {
        const auto base = expression(depth + 1);
        expect(',');
        const int power = exponent(expression(depth + 1));
        if (base.is_zero() && power <= 0)
          throw std::domain_error("zero raised to a nonpositive power");
        if (power <= 0)
          bases.push_back(base);
        result = GiNaC::pow(base, power);
        // Bound growth in nested powers after GiNaC combines exponents
        // and evaluates powers of numeric coefficients.
        encode_expression(result);
      } else if (op == "add" || op == "mul") {
        GiNaC::exvector args;
        do {
          args.push_back(expression(depth + 1));
        } while (take(','));
        result = op == "add" ? GiNaC::ex(GiNaC::add(args))
                             : GiNaC::ex(GiNaC::mul(args));
      } else {
        throw std::invalid_argument("unsupported expression operator");
      }
      expect(']');
    }
    expect('}');
    return result;
  }
};

} // namespace

GiNaC::numeric parse_rational(std::string_view text) {
  const auto digits = [](std::string_view s) {
    return !s.empty() &&
           s.find_first_not_of("0123456789") == std::string_view::npos;
  };
  const auto slash = text.find('/');
  auto numerator = text.substr(0, slash);
  if (!numerator.empty() &&
      (numerator.front() == '-' || numerator.front() == '+'))
    numerator.remove_prefix(1);
  if (text.size() > max_number_size || !digits(numerator))
    throw std::invalid_argument("invalid rational numerator or size");
  if (slash != std::string_view::npos) {
    const auto denominator = text.substr(slash + 1);
    if (!digits(denominator) ||
        denominator.find_first_not_of('0') == std::string_view::npos)
      throw std::invalid_argument("expected a positive integer denominator");
  }
  return GiNaC::numeric(std::string(text).c_str());
}

std::string encode_expression(const GiNaC::ex &expression) {
  return GiNaC::is_a<GiNaC::add>(expression) ? sum_text(expression, 0)
                                             : product(expression, 0).render();
}

GiNaC::ex decode_expression(std::string_view text,
                            std::vector<GiNaC::ex> *nonzero) {
  Reader reader{text, {}};
  const auto result = reader.expression(0);
  if (reader.rest.find_first_not_of(" \r\n\t") != std::string_view::npos)
    throw std::invalid_argument("trailing data after expression");
  // A product of individually valid powers can exceed the exponent bound.
  encode_expression(result);
  if (nonzero)
    nonzero->insert(nonzero->end(), reader.bases.begin(), reader.bases.end());
  return result;
}

} // namespace spinach
