from __future__ import annotations

import argparse
import os
import shutil
import sys
from pathlib import Path

from spinach_docs import __version__
from spinach_docs.api_docs import (
    check_api_docs_fresh,
    check_doxygen,
    check_site_build,
    generate_api_docs,
)
from spinach_docs.paths import ROOT


def _default_zensical() -> Path:
    venv = os.environ.get("DOCS_VENV", ".venv-docs")
    return ROOT / venv / "bin" / "zensical"


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="spinach-docs",
        description="Spinach documentation tooling (Doxygen API reference + Zensical site).",
    )
    parser.add_argument(
        "--version",
        action="version",
        version=f"%(prog)s {__version__}",
    )

    subparsers = parser.add_subparsers(dest="command", required=True)

    generate = subparsers.add_parser(
        "generate-api",
        help="Run Doxygen and convert the public C++ API into Markdown for Zensical.",
    )
    generate.add_argument(
        "--output",
        type=Path,
        default=None,
        help="Output directory (default: docs/reference/api).",
    )

    subparsers.add_parser(
        "check-api",
        help="Fail if public headers have Doxygen issues or generated API docs are stale.",
    )

    check_doxy = subparsers.add_parser(
        "check-doxygen",
        help="Fail if Doxygen reports warnings or errors for public headers.",
    )

    check_site = subparsers.add_parser(
        "check-site",
        help="Build the Zensical site (requires docs optional dependencies).",
    )
    check_site.add_argument(
        "--zensical",
        type=Path,
        default=_default_zensical(),
        help="Path to the zensical executable (default: .venv-docs/bin/zensical).",
    )

    subparsers.add_parser(
        "check",
        help="Run check-doxygen, check-api freshness, and check-site.",
    )

    return parser


def main(argv: list[str] | None = None) -> None:
    parser = _build_parser()
    args = parser.parse_args(argv)

    if args.command == "generate-api":
        generate_api_docs(api_dir=args.output)
        return

    if args.command == "check-doxygen":
        check_doxygen()
        return

    if args.command == "check-api":
        check_doxygen()
        check_api_docs_fresh()
        return

    if args.command == "check-site":
        zensical = args.zensical
        if not zensical.is_file() or not os.access(zensical, os.X_OK):
            die_msg = (
                f"zensical not found at {zensical}; run make ensure-docs or "
                "pip install -e '.[docs]'"
            )
            print(f"error: {die_msg}", file=sys.stderr)
            raise SystemExit(1)
        generate_api_docs()
        check_site_build(zensical)
        return

    if args.command == "check":
        check_doxygen()
        check_api_docs_fresh()
        zensical = _default_zensical()
        if zensical.is_file() and os.access(zensical, os.X_OK):
            generate_api_docs()
            check_site_build(zensical)
        else:
            print(
                "warning: skipping site build; zensical not installed "
                f"({zensical})",
                file=sys.stderr,
            )
        return

    parser.error(f"unknown command: {args.command}")


if __name__ == "__main__":
    main()
