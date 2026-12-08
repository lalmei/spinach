"""Check the algebra and diagnostics returned by the YAML CLI."""

from pathlib import Path
import subprocess
import sys
import tempfile


def main(cli: str, four_point: str) -> None:
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "input.yaml"

        def evaluate(source: str, *options: str) -> subprocess.CompletedProcess:
            path.write_text(source, encoding="utf-8")
            return subprocess.run(
                [cli, "eval", *options, str(path)], capture_output=True, text=True
            )

        def expect(source: str, output: str, *options: str) -> None:
            result = evaluate(source, *options)
            if result.returncode or result.stdout.rstrip() != output:
                raise AssertionError(
                    (source, result.returncode, result.stdout, result.stderr)
                )

        def reject(source: str, message: str) -> None:
            result = evaluate(source)
            if result.returncode == 0 or message not in result.stderr:
                raise AssertionError(
                    (source, result.returncode, result.stdout, result.stderr)
                )

        expect(Path(four_point).read_text(encoding="utf-8"), "0")
        expect("add: [x, {neg: {symbol: x}}]", "0")
        trace = "to_mandelstam: {trace_massless_slashes: [1, 2]}"
        expect(trace, "2 s_{12}", "--format", "latex")
        expect("dirac_trace: {dimension: D, word: [gamma5, gamma5]}", "4")
        expect(
            "dirac_trace: {dimension: D, hv_frame: [t,x,y,z], "
            "word: [gamma5, {slash: t}, {slash: x}, {slash: y}, {slash: z}]}",
            "-4*I",
        )
        reject("dirac_trace: {dimension: D, word: [gamma5]}", "unpaired gamma5")
        reject("dirac_trace: {dimension: D, word: [], scheme: HV}", "unknown dirac_trace")
        expect(
            "dirac_trace: {dimension: D, terms: ["
            "{coefficient: x, word: [{slash: p}, {slash: q}]}, "
            "{coefficient: {neg: x}, word: [{slash: p}, {slash: q}]}]}", "0"
        )
        chain = "expand_massless_chain: {chirality: square, chain: {chain: [a, p, b]}}"
        expect(chain, r"\langle p\,b\rangle [a\,p]", "--format", "latex")
        expr = "expression: {sij: [1, 2]}\nformat: latex\n"
        expect(expr, "s_{12}")
        expect(expr, "__spinach_sij(1,2)", "--format", "internal")
        reject(chain.replace("square", "right"), "chirality must be angle or square")
        reject(
            "kinematics: {massless: [p], massive: [p]}\nexpression: x", "conflicting"
        )
        reject(
            "kinematics: {momentum_conservation: [[1, 1]]}\nexpression: x", "distinct"
        )
        reject("kinematics: {momenta: [p]}\nexpression: x", "unknown kinematics key")
        massive = "kinematics: {massive: [p]}\nexpression: "
        for operation in (
            "{trace_massless_slashes: [p, p]}",
            "{expand_massless_chain: {chirality: angle, chain: {chain: [a, p, b]}}}",
            "{expand_massless_chain: {chirality: angle, chain: {chain: [p, a, b]}}}",
            "{to_mandelstam: {mul: [{spa: [p, b]}, {spb: [b, p]}]}}",
        ):
            reject(massive + operation, "declared massive momentum: p")
        pole = (
            "kinematics: {massless: [a, b, c], momentum_conservation: [[a, b, c]]}\n"
            "expression: {pow: [{sij: [a, b]}, {number: -1}]}\nsimplify: true"
        )
        reject(pole, "division by zero")


if __name__ == "__main__":
    main(*sys.argv[1:])
