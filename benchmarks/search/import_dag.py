"""Convert an all-outgoing spinor-factor-dag-v1 packet to Spinach JSON/YAML."""

import argparse
import gzip
import json
from fractions import Fraction
from pathlib import Path


def convert(packet):
    source = packet["source_dag"]
    labels = source["labels"]
    relations = source["relations"]
    if not labels or len(set(labels)) != len(labels) or not all(
        isinstance(i, str) and i for i in labels
    ):
        raise ValueError("expected distinct nonempty string labels")
    groups = []
    for row in relations:
        if len(row) != len(labels) or set(row) - {0, 1} or sum(row) < 2:
            raise ValueError("only all-outgoing conservation is supported")
        groups.append([i for i, used in zip(labels, row) if used])

    def expression(dag):
        if (dag["schema"] != "spinor-factor-dag-v1" or dag["labels"] != labels
                or dag["relations"] != relations or dag.get("references")):
            raise ValueError("unsupported schema or inconsistent kinematics")
        nodes = []

        def ref(k):
            if type(k) is not int or not 0 <= k < len(nodes):
                raise ValueError("invalid DAG index")
            return nodes[k]

        for node in dag["nodes"]:
            op = node["type"]
            if op == "bracket":
                i, j = node["labels"]
                if i not in labels or j not in labels:
                    raise ValueError("unknown bracket label")
                value = {{"a": "spa", "s": "spb"}[node["kind"]]: [i, j]}
            elif op == "rational":
                value = {"number": str(Fraction(int(node["numerator"]), int(node["denominator"])))}
            elif op == "power" and type(node["exponent"]) is int:
                value = {"pow": [ref(node["base"]), {"number": str(node["exponent"])}]}
            elif op in ("add", "multiply") and node["children"]:
                value = {"add" if op == "add" else "mul": list(map(ref, node["children"]))}
            else:
                raise ValueError(f"unsupported node {op}")
            nodes.append(value)
        return ref(dag["root"])

    return {"kinematics": {"massless": labels, "momentum_conservation": groups},
            "expression": expression(source),
            "nonzero": [expression(g) for g in packet["source_nonzero_guards"]]}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--stream", action="store_true",
                        help="emit expression then guard trees, one per line for C++ tests")
    args = parser.parse_args()
    with (gzip.open if args.source.suffix == ".gz" else open)(args.source, "rt") as stream:
        document = convert(json.load(stream))
    trees = [document["expression"], *document["nonzero"]] if args.stream else [document]
    args.output.write_text("".join(json.dumps(t, separators=(",", ":")) + "\n" for t in trees))
