"""Build and time the C++ driver and compare exact symbolic outputs with FORM."""

import argparse
import os
import random
import re
import shlex
import statistics
import subprocess
import sys
import tempfile
import time
from pathlib import Path


def fixtures(size):
    def trace(*word, mass=0, hv=False):
        return (1, mass, "hv" if hv else "paired", word)

    yield "contracted", [trace("@mu", "p", "@mu", "q")]
    for length in (4, 6, 8, 10, 12):
        yield f"slashes-{length}", [trace(*(f"p{i}" for i in range(length)))]

    for name, axial, hv in (
        ("vector-polarization", False, False),
        ("axial-polarization", True, False),
        ("axial-polarization-HV", True, True),
    ):
        # Full numerator, with l+q expanded only by linearity.
        first = ["@mu", "5"] if axial else ["@mu"]
        second = ["@nu", "5"] if axial else ["@nu"]
        yield (
            name,
            [
                trace(*first, *a, *second, *b, mass=int(not a) + int(not b), hv=hv)
                for a in (["l"], [])
                for b in (["l"], ["q"], [])
            ],
        )
    yield "odd-gamma5-HV", [trace("5", "e0", "e1", "e2", "e3", hv=True)]
    yield "odd-gamma5-HV-D", [trace("5", "@mu", "e0", "e1", "e2", "e3", "@mu", hv=True)]
    yield "odd-gamma5-HV-generic", [trace("5", "p", "q", "k", "l", hv=True)]
    rng = random.Random(88491)
    batch = []
    for i in range(size):
        word = rng.choices(["p", "q", "l", "k", "r", "s"], k=2 + 2 * (i % 3))
        if i % 4 == 0:
            word = ["@mu", word[0], "@nu", *word[1:], "@mu", "@nu"]
        elif i % 4 == 1:
            word = ["@mu", *word[:-1], "@mu", word[-1]]
        else:
            word = ["@mu", word[0], "@mu", *word[1:]]
        if i % 2:
            word[1:1] = ["5"]
            word.insert(len(word) - 1, "5")
        batch.append((rng.choice((-3, -2, -1, 1, 2, 3)), i % 3, "paired", word))
    yield "mixed-batch", batch


def form_job(rows, dimension, difference=None):
    vectors, indices, terms = set(), set(), []
    frame = ["e0", "e1", "e2", "e3"]
    hv = False
    for weight, power, scheme, word in rows:
        factors, phase = [], ""
        for factor in word:
            if factor == "5":
                if scheme == "hv":
                    hv = True
                    vectors.update(frame)
                    factors.extend(frame)
                    phase += "*i_"
                else:
                    factors.append("5_")
            elif factor.startswith("@"):
                indices.add(factor[1:])
                factors.append(factor[1:])
            else:
                vectors.add(factor)
                factors.append(factor)
        terms.append(f"+({weight})*m^{power}{phase}*g_(1,{','.join(factors)})")
    code = ["Off Statistics;", "Symbols D,eps,m;", "Dimension D;"]
    for kind, labels in (("Vectors", vectors), ("Indices", indices)):
        if labels:
            code.append(kind + " " + ",".join(sorted(labels)) + ";")
    code += ["Local result =", *terms, ";", "TraceN,1;", "Contract;"]
    if hv:
        for i, p in enumerate(frame):
            for j in range(i, len(frame)):
                entry = (1 if i == 0 else -1) if i == j else 0
                code.append(f"id {p}.{frame[j]}={entry};")
    if dimension == "eps":
        code.append("id D=2-2*eps;")
    code.append(".sort")
    if difference is not None:
        code += [
            "Local delta = result - (",
            difference,
            ");",
            ".sort",
            '#write "CHECK %E",delta',
        ]
    return "\n".join([*code, ".end", ""])


def measure(cmd, cwd):
    # wait4 gives per-child RSS, including for sequential samples in one driver.
    start = time.perf_counter()
    with subprocess.Popen(cmd, cwd=cwd, stdout=subprocess.DEVNULL) as proc:
        _, status, usage = os.wait4(proc.pid, 0)
        proc.returncode = os.waitstatus_to_exitcode(status)
        if proc.returncode:
            raise RuntimeError(f"{cmd} exited with {proc.returncode}")
    rss = usage.ru_maxrss / (2**20 if sys.platform == "darwin" else 1024)
    return time.perf_counter() - start, rss, usage.ru_utime + usage.ru_stime


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--form", default="form")
    parser.add_argument("--build", type=Path, default=Path("build"))
    parser.add_argument(
        "--baseline-runner", type=Path,
        help="also time a previously built dirac_runner on the same input batches",
    )
    parser.add_argument("--samples", type=int, default=5)
    parser.add_argument("--batch", type=int, default=1024)
    args = parser.parse_args()
    if min(args.samples, args.batch) < 1:
        parser.error("samples and batch must be positive")
    root = Path(__file__).resolve().parents[1]
    build = args.build.resolve()
    print("case,dimension,input_words,engine,median_ms,peak_MiB,median_cpu_ms", flush=True)
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        runner = work / "dirac_runner"
        flags = subprocess.check_output(
            ["pkg-config", "--cflags", "--libs", "ginac"], text=True
        )
        subprocess.run(
            [
                os.environ.get("CXX", "c++"),
                "-std=c++17",
                "-O3",
                str(root / "benchmarks/dirac_runner.cpp"),
                "-o",
                str(runner),
                "-I" + str(root / "include"),
                "-L" + str(build),
                "-lspinach",
                "-Wl,-rpath," + str(build),
                *shlex.split(flags),
            ],
            check=True,
        )
        for name, rows in fixtures(args.batch):
            (work / "batch").write_text(
                "".join(
                    f"{w} {m} {mode} {' '.join(word)}\n" for w, m, mode, word in rows
                )
            )
            dims = ("D", "eps") if name in ("contracted", "mixed-batch") else ("D",)
            for dim in dims:
                native = [runner, "batch", dim]
                result = subprocess.check_output(
                    native + ["verify"], text=True, cwd=work
                )
                result = re.sub(r"\bI\b", "i_", result)
                frm = [args.form, "-q", "job.frm"]
                job = work / "job.frm"
                job.write_text(form_job(rows, dim, result))
                check = subprocess.run(
                    frm, check=False, cwd=work, text=True, capture_output=True
                )
                if check.returncode or not re.search(
                    r"^CHECK\s+0\s*$", check.stdout, re.MULTILINE
                ):
                    raise RuntimeError(
                        f"{name}/{dim} mismatch: {check.stdout[-2000:]} {check.stderr}"
                    )
                job.write_text(form_job(rows, dim))
                commands = {"Spinach": native + ["time"], "FORM": frm}
                if args.baseline_runner:
                    commands["Spinach-before"] = [
                        args.baseline_runner.resolve(), "batch", dim, "time"
                    ]
                times = {key: [] for key in commands}
                for i in range(args.samples + 1):
                    order = list(commands)
                    offset = i % len(order)
                    for key in order[offset:] + order[:offset]:
                        sample = measure(commands[key], work)
                        if i:  # discard first warmup
                            times[key].append(sample)
                for key, samples in times.items():
                    wall = statistics.median(s[0] for s in samples) * 1000
                    cpu = statistics.median(s[2] for s in samples) * 1000
                    peak = max(s[1] for s in samples)
                    print(
                        f"{name},{dim},{len(rows)},{key},{wall:.2f},{peak:.1f},{cpu:.2f}",
                        flush=True,
                    )


if __name__ == "__main__":
    main()
