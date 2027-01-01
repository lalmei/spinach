"""Exercise the searchable CLI format and its independent proof verifier."""

from copy import deepcopy
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def run(cli: str, *args: str) -> subprocess.CompletedProcess:
    return subprocess.run([cli, *args], capture_output=True, text=True)


def main(cli: str, fixture: str) -> None:
    with tempfile.TemporaryDirectory() as directory:
        proof_path = Path(directory) / "proof.json"
        first = run(cli, "search", fixture, "--explore", "--budget", "2000",
                    "--depth", "16", "--growth", "2", "--seed", "0")
        if first.returncode:
            raise AssertionError((first.stdout, first.stderr))
        data = json.loads(first.stdout)
        expected = {"expression", "proof", "termination", "states", "candidates",
                    "initial_terms", "final_terms", "nodes"}
        if set(data) != expected:
            raise AssertionError(f"unexpected output fields: {set(data)}")
        if set(data["proof"]) != {"source", "endpoint", "nonzero", "steps"}:
            raise AssertionError("unexpected proof fields")
        if (data["initial_terms"], data["final_terms"]) != (11, 1):
            raise AssertionError("exploration did not reach the one-term result")
        if not data["proof"]["steps"]:
            raise AssertionError("expected a nonempty exploration proof")

        def terms(encoded: str) -> int:
            tree = json.loads(encoded)
            return len(tree["add"]) if "add" in tree else 1

        first_step = data["proof"]["steps"][0]
        if (terms(first_step["before"]), terms(first_step["after"])) != (11, 12):
            raise AssertionError("first exploration move should grow from 11 to 12 terms")
        for step in data["proof"]["steps"]:
            if set(step) != {"rule", "before", "after", "term", "labels", "conserved"}:
                raise AssertionError(f"unexpected proof step: {step}")
            if not isinstance(step["before"], str) or not isinstance(step["after"], str):
                raise AssertionError("step equations must be raw encoded strings")
        if data["candidates"] < 0 or data["states"] < 1:
            raise AssertionError("invalid search counters")

        second = run(cli, "search", fixture, "--explore", "--budget", "2000",
                     "--depth", "16", "--growth", "2", "--seed", "0")
        if second.returncode or first.stdout != second.stdout:
            raise AssertionError("search output was not reproducible")

        proof_path.write_text(first.stdout, encoding="utf-8")
        verified = run(cli, "verify", fixture, str(proof_path))
        if verified.returncode or verified.stdout.strip() != "verified":
            raise AssertionError((verified.stdout, verified.stderr))

        greedy = run(cli, "search", fixture, "--seed", "0", "--depth", "16")
        if greedy.returncode:
            raise AssertionError((greedy.stdout, greedy.stderr))
        greedy_data = json.loads(greedy.stdout)
        if (greedy_data["initial_terms"], greedy_data["final_terms"]) != (11, 11):
            raise AssertionError("greedy search should retain the 11-term plateau")

        bounded = run(cli, "search", fixture, "--explore", "--growth", "0")
        if bounded.returncode or json.loads(bounded.stdout)["final_terms"] != 11:
            raise AssertionError("zero growth should block the plateau escape")

        for mutate in (
            lambda p: p["proof"].__setitem__("source", "{}"),
            lambda p: p["proof"]["steps"][0].__setitem__("after", "{}"),
            lambda p: p["proof"]["steps"][0]["labels"].reverse(),
            lambda p: p["proof"]["steps"][0]["conserved"].pop(),
            lambda p: p["proof"]["steps"][0].__setitem__("rule", "schouten"),
            lambda p: p["proof"]["steps"][0].__setitem__("term", '{"number":"1"}'),
            lambda p: p["proof"]["nonzero"].pop(),
            lambda p: p["proof"].__setitem__("extra", True),
            lambda p: p["proof"]["steps"][0].__setitem__("extra", True),
        ):
            changed = deepcopy(data)
            mutate(changed)
            proof_path.write_text(json.dumps(changed), encoding="utf-8")
            rejected = run(cli, "verify", fixture, str(proof_path))
            if rejected.returncode == 0:
                raise AssertionError("mutated proof was accepted")

        unsupported = Path(directory) / "unsupported.yaml"
        unsupported.write_text("expression: {to_mandelstam: {spa: [1, 2]}}\n",
                               encoding="utf-8")
        rejected = run(cli, "search", str(unsupported))
        if rejected.returncode == 0:
            raise AssertionError((rejected.stdout, rejected.stderr))

        cancelled = Path(directory) / "cancelled.yaml"
        cancelled.write_text(
            'expression: {mul: [{spa: ["1", "2"]}, '
            '{pow: [{spa: ["1", "2"]}, {number: "-1"}]}]}\n',
            encoding="utf-8",
        )
        cancelled_result = run(cli, "search", str(cancelled))
        if cancelled_result.returncode:
            raise AssertionError((cancelled_result.stdout, cancelled_result.stderr))
        if not json.loads(cancelled_result.stdout)["proof"]["nonzero"]:
            raise AssertionError("cancelled denominator lost its nonzero guard")

        for source in (
            'expression: {symbol: x}\n',
            'expression: {number: "1"}\nexpression: {number: "2"}\n',
            'expression: {number: "1"}\nnonzero: []\nnonzero: [{spa: ["1","1"]}]\n',
            'expression: {number: "1"}\nnonzerro: [{spa: ["1","1"]}]\n',
            'expression: {number: "1"}\nkinematics: {}\nkinematics: {}\n',
            'expression: {number: "1"}\nkinematics: {massless: [1], massless: [2]}\n',
            'expression: {number: "1"}\nnonzero: [{to_mandelstam: {spa: ["1", "2"]}}]\n',
        ):
            unsupported.write_text(source, encoding="utf-8")
            rejected = run(cli, "search", str(unsupported))
            if rejected.returncode == 0:
                raise AssertionError("unsupported expression or domain guard was accepted")

        changed = deepcopy(data)
        atom = {"spa": ["1", "2"]}
        changed["expression"] = {"mul": [atom, {"pow": [atom, {"number": "-1"}]}]}
        proof_path.write_text(json.dumps(changed), encoding="utf-8")
        rejected = run(cli, "verify", fixture, str(proof_path))
        if rejected.returncode == 0:
            raise AssertionError("noncanonical output with a hidden denominator was accepted")


if __name__ == "__main__":
    main(*sys.argv[1:])
