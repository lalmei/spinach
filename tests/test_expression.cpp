#include <spinach/expression.hpp>
#include <spinach/spinor.hpp>

#include <stdexcept>

namespace {
void check(bool ok) {
  if (!ok)
    throw std::runtime_error("expression codec regression");
}

template <class F> void reject(F action) {
  try {
    action();
  } catch (const std::logic_error &) {
    return;
  }
  throw std::runtime_error("expected an invalid expression to fail");
}

void round_trip(const GiNaC::ex &expression) {
  const auto text = spinach::encode_expression(expression);
  const auto decoded = spinach::decode_expression(text);
  check(decoded.is_equal(expression));
  check(spinach::encode_expression(decoded) == text);
}
} // namespace

int main() {
  using namespace spinach;
  using GiNaC::numeric;

  const auto b = spb("3", "4");
  const auto a = spa("2", "1");
  const auto s = sij("1", "3");
  // Creation order and GiNaC's internal comparison order must not leak out.
  check(encode_expression(a + b + s) ==
        R"({"add":[{"sij":["1","3"]},{"spa":["2","1"]},{"spb":["3","4"]}]})");
  check(encode_expression(numeric(-2, 3) * b * a) ==
        R"({"mul":[{"number":"-2/3"},{"spa":["2","1"]},{"spb":["3","4"]}]})");
  // GiNaC may move the minus sign to an overall coefficient internally.
  check(
      encode_expression(1 / (a - b)) ==
      R"({"pow":[{"add":[{"mul":[{"number":"-1"},{"spb":["3","4"]}]},{"spa":["2","1"]}]},{"number":"-1"}]})");
  round_trip(0);
  round_trip((a + b) * (a - b) * numeric(-7, 11) / GiNaC::pow(s - b, 3));
  round_trip(GiNaC::pow(a, -1024));
  round_trip(spa("a,b", "c") - spa("a", "b,c"));
  round_trip(spb("λ\n(,)\"\\", std::string("a\0b", 3)));
  round_trip(parse_rational("123456789123456789123456789123456789/11"));
  check(parse_rational("+002/06") == numeric(1, 3));
  for (const auto *bad :
       {"", "-", "1.0", "3i", "1e6", "3/4/5", "1/-2", "1/00", "1/", "/9", " 7"})
    reject([&] { parse_rational(bad); });
  reject([] { parse_rational(std::string(4097, '9')); });

  const std::string cancel =
      R"({"mul":[{"spa":["2","1"]},{"pow":[{"spa":["2","1"]},{"number":"-1"}]}]})";
  std::vector<GiNaC::ex> bases{s};
  check(decode_expression(cancel, &bases).is_equal(1));
  check(bases.size() == 2 && bases[0].is_equal(s) && bases[1].is_equal(a));
  reject([&] { decode_expression(cancel + "{}", &bases); });
  check(bases.size() == 2);
  check(
      decode_expression(R"({"pow":[{"spa":["2","1"]},{"number":"0"}]})", &bases)
          .is_equal(1));
  check(bases.size() == 3 && bases.back().is_equal(a));
  reject([&] {
    decode_expression("{\"mul\":[" + encode_expression(GiNaC::pow(a, 1024)) +
                      "," + encode_expression(a) + "]}");
  });
  reject(
      [] { decode_expression(R"({"pow":[{"number":"0"},{"number":"0"}]})"); });
  reject(
      [] { decode_expression(R"({"pow":[{"number":"0"},{"number":"-1"}]})"); });
  reject([] {
    decode_expression(R"({"pow":[{"spa":["1","2"]},{"number":"1025"}]})");
  });
  reject([] {
    decode_expression(R"({"pow":[{"spa":["1","2"]},{"number":"1/2"}]})");
  });
  reject([] { decode_expression(R"({"spa":["a","b","c"]})"); });
  reject([] { decode_expression(R"({"spa":["a","\u00xy"]})"); });
  reject([] { decode_expression(R"({"other":["a","b"]})"); });
  reject([] { decode_expression(R"({"add":[]})"); });
  reject([] { encode_expression(GiNaC::symbol("__spinach_spa(2,1)")); });
  reject([] { encode_expression(numeric(0.5)); });
  reject([] { encode_expression(GiNaC::I); });
  reject([&] { encode_expression(GiNaC::sqrt(a)); });
  reject([&] { encode_expression(GiNaC::pow(a, 1025)); });
  std::string nested = encode_expression(a);
  for (unsigned i = 0; i < 129; ++i)
    nested = "{\"mul\":[" + nested + "]}";
  reject([&] { decode_expression(nested); });
}
