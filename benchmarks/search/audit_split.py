"""Cross-check Spinach's split-helicity proofs with spinor-simplify 2.0.6.

Optional research tool. Run with the pinned upstream package on PYTHONPATH.
The C++ build, tests and normal benchmark runner do not import this module.
"""

import argparse
from fractions import Fraction
import gzip
import json
from pathlib import Path
import subprocess

from spinor_simplify import CutDAG, __version__, load_packet, verify_path_and_domain
from spinor_simplify.core.dag import extract_guards, measure_laurent, metric

from import_dag import convert

PACKET = Path(__file__).parent / "inputs/tree6_nmhv_split.json.gz"
# The upstream exact_chart verifier uses the first four labels as bases.
PIVOTS = ["1", "2", "3", "4"]


def export(tree, source):
    """Translate a canonical Spinach expression without algebraic rewrites."""
    nodes = []

    def emit(node):
        (op, args), = node.items()
        if op == "number":
            c = Fraction(args)
            row = dict(type="rational", numerator=str(c.numerator),
                       denominator=str(c.denominator))
        elif op in ("spa", "spb"):
            row = dict(type="bracket", kind="a" if op == "spa" else "s", labels=args)
        elif op == "pow":
            row = dict(type="power", base=emit(args[0]), exponent=int(args[1]["number"]))
        elif op in ("add", "mul"):
            row = dict(type="add" if op == "add" else "multiply",
                       children=[emit(arg) for arg in args])
        else:
            raise ValueError(f"unexpected operator {op}")
        nodes.append(row)
        return len(nodes) - 1

    return CutDAG(dict(source.record, root=emit(tree), nodes=nodes))


def guard_key(dag):
    # Compare the actual polynomials up to nonzero rational scaling.
    terms = sorted(measure_laurent(dag).items())
    if not terms:
        raise ValueError("identically zero guard")
    return tuple((key, c / terms[0][1]) for key, c in terms)


def poles(dag):
    # Inspect the syntax before collection, including any canceled poles.
    return {guard_key(CutDAG(record)) for record in extract_guards(dag)}


def audit(packet, result):
    source = packet.source_dag
    proof = result["proof"]
    decoded = export(json.loads(proof["source"]), source)
    if measure_laurent(decoded) != measure_laurent(source):
        raise ValueError("source coefficients differ")
    guards = {guard_key(CutDAG(g)) for g in packet.source_nonzero_guards}
    if guards != {guard_key(export(json.loads(g), source)) for g in proof["nonzero"]}:
        raise ValueError("domain mismatch")
    allowed = poles(source)
    for kind, pair in (("spa", PIVOTS[:2]), ("spb", PIVOTS[2:])):
        if guard_key(export({kind: pair}, source)) not in allowed:
            raise ValueError("upstream chart would need an extra guard")
    if poles(decoded) != allowed or not allowed <= guards:
        raise ValueError("source poles changed or missing from declared guards")

    # Spinach checks the original rules. Independently certify each adjacent
    # pair of expressions by a new upstream exact_chart equality on (12,34).
    current = source
    edges, counts = [], [metric(source)["T"]]
    for step in proof["steps"]:
        following = export(json.loads(step["after"]), source)
        if not poles(following) <= allowed:
            raise ValueError("new inverse base")
        edges.append(dict(kind="direct", method="exact_chart", source=current.digest,
                          endpoint=following.record, proof={"pivots": PIVOTS}))
        current = following
        counts.append(metric(current)["T"])
    if current.digest != export(result["expression"], source).digest:
        raise ValueError("endpoint mismatch")
    if (None in counts or counts[0] != result["initial_terms"]
            or counts[-1] != result["final_terms"]):
        raise ValueError("unavailable or inconsistent term count")
    report = verify_path_and_domain(packet, edges, seconds=300)
    if not report["accepted"] or report["replayed_endpoint"] != current.digest:
        raise ValueError("upstream replay or common-domain witness failed")
    return dict(terms=counts, guards=len(guards), source_poles=len(allowed),
                final_poles=len(poles(current)), upstream_C=metric(current)["C"],
                verified_edges=len(edges), witness=report["spinors"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cli", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    if __version__ != "2.0.6":
        raise ValueError("use spinor-simplify 2.0.6 from the benchmark README")
    packet = load_packet(PACKET)
    if packet.source_sha256 != "c26e18e0dea45ef898405fc8773521f31207ea389d3a887aa3ed858e1d823c5f":
        raise ValueError("expected the pinned split-helicity source packet")
    source = args.output / "split.yaml"
    with gzip.open(PACKET, "rt") as stream:
        source.write_text(json.dumps(convert(json.load(stream))))
    for name, limit, flags in (("chart", 0, []), ("greedy", 4000, []),
                               ("search", 4000, ["--explore"])):
        proof = args.output / f"{name}.json"
        with proof.open("w") as stream:
            subprocess.run([args.cli, "search", source, "--budget", str(limit),
                            "--depth", "48", "--growth", "2", "--seed", "0", *flags],
                           stdout=stream, check=True)
        subprocess.run([args.cli, "verify", source, proof], check=True)
        summary = audit(packet, json.loads(proof.read_text()))
        print(name, json.dumps(summary), flush=True)


if __name__ == "__main__":
    main()
