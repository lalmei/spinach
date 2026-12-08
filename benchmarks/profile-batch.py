"""Prepare the 8,192-word symbolic-D fixture for repeated in-process sampling."""

import argparse
from pathlib import Path

from dirac_bench import fixtures, form_job


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--iterations", type=int, default=256)
    args = parser.parse_args()
    if args.iterations < 1:
        parser.error("iterations must be positive")
    args.directory.mkdir(parents=True, exist_ok=True)
    rows = dict(fixtures(8192))["mixed-batch"]
    (args.directory / "batch").write_text(
        "".join(f"{w} {m} {s} {' '.join(word)}\n" for w, m, s, word in rows)
    )
    job = form_job(rows, "D")
    declarations, body = job.split("Local result =", maxsplit=1)
    body = body.removesuffix(".end\n")
    (args.directory / "mixed.frm").write_text(
        f"{declarations}#do i=1,{args.iterations}\n"
        f"Local result ={body}Drop result;\n.sort\n#enddo\n.end\n"
    )


if __name__ == "__main__":
    main()
