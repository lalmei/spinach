from __future__ import annotations

import os
import platform
import shutil
import subprocess
import sys
import tempfile
import urllib.request
import zipfile
from pathlib import Path

from spinach_docs.paths import (
    API_DIR,
    DOXYBOOK2,
    DOXYBOOK_CONFIG,
    DOXYFILE,
    DOXYGEN_XML,
    ROOT,
)

DOXYBOOK2_VERSION = os.environ.get("DOXYBOOK2_VERSION", "v1.5.0")


def log(message: str) -> None:
    print(f"==> {message}", flush=True)


def die(message: str, code: int = 1) -> None:
    print(f"error: {message}", file=sys.stderr, flush=True)
    raise SystemExit(code)


def require_cmd(name: str) -> None:
    if shutil.which(name) is None:
        die(f"missing required command: {name}")


def ensure_doxybook2() -> Path:
    override = os.environ.get("DOXYBOOK2")
    if override:
        path = Path(override)
        if not path.is_file() or not os.access(path, os.X_OK):
            die(f"DOXYBOOK2 is not executable: {path}")
        return path

    if DOXYBOOK2.is_file() and os.access(DOXYBOOK2, os.X_OK):
        return DOXYBOOK2

    require_cmd("curl")
    require_cmd("unzip")

    system = platform.system().lower()
    machine = platform.machine().lower()

    if system == "linux":
        if machine in {"aarch64", "arm64"}:
            die(
                "doxybook2 has no linux-arm64 release; set DOXYBOOK2 to a local binary"
            )
        asset = f"doxybook2-linux-amd64-{DOXYBOOK2_VERSION}.zip"
    elif system == "darwin":
        asset = f"doxybook2-osx-amd64-{DOXYBOOK2_VERSION}.zip"
    else:
        die(f"unsupported OS for automatic doxybook2 install: {system}")

    url = (
        "https://github.com/matusnovak/doxybook2/releases/download/"
        f"{DOXYBOOK2_VERSION}/{asset}"
    )

    log(f"downloading doxybook2 {DOXYBOOK2_VERSION}")
    DOXYBOOK2.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmpdir:
        archive = Path(tmpdir) / "doxybook2.zip"
        urllib.request.urlretrieve(url, archive)
        with zipfile.ZipFile(archive) as zf:
            zf.extractall(tmpdir)
        shutil.copy2(Path(tmpdir) / "bin" / "doxybook2", DOXYBOOK2)
        DOXYBOOK2.chmod(0o755)

    return DOXYBOOK2


def write_api_index(api_dir: Path) -> None:
    api_dir.mkdir(parents=True, exist_ok=True)
    (api_dir / "index.md").write_text(
        """# C++ API reference

This section is generated from Doxygen comments in `include/spinach/*.hpp`.
Regenerate it with:

```sh
make docs-api
# or
spinach-docs generate-api
```

## Entry points

- [spinach namespace](Namespaces/namespacespinach.md) — functions, enums, and structs
- [Header index](Files/index.md) — documentation grouped by header file

For narrative examples and conventions, see [Spinor API](../spinor-api.md).
""",
        encoding="utf-8",
    )


def run_doxygen(*, warn_as_error: bool = False) -> subprocess.CompletedProcess[str]:
    require_cmd("doxygen")
    DOXYGEN_XML.parent.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    if warn_as_error:
        env["DOXYGEN_WARN_AS_ERROR"] = "YES"
    return subprocess.run(
        ["doxygen", str(DOXYFILE)],
        cwd=ROOT,
        env=env,
        text=True,
        capture_output=True,
        check=False,
    )


def _doxygen_issues(output: str) -> list[str]:
    issues: list[str] = []
    for line in output.splitlines():
        stripped = line.strip()
        if not stripped:
            continue
        lower = stripped.lower()
        if lower.startswith("warning:") or lower.startswith("error:"):
            issues.append(stripped)
    return issues


def check_doxygen(*, warn_as_error: bool = True) -> None:
    log("checking doxygen comments")
    result = run_doxygen(warn_as_error=warn_as_error)
    if result.stdout:
        print(result.stdout, end="", flush=True)
    if result.stderr:
        print(result.stderr, end="", file=sys.stderr, flush=True)

    issues = _doxygen_issues(result.stdout) + _doxygen_issues(result.stderr)
    if result.returncode != 0:
        die(f"doxygen failed with exit code {result.returncode}")
    if issues:
        die(
            "doxygen reported documentation issues:\n" + "\n".join(f"  - {i}" for i in issues)
        )
    log("doxygen check passed")


def convert_doxygen_xml(api_dir: Path) -> None:
    if not DOXYGEN_XML.is_dir():
        die(f"doxygen XML output missing at {DOXYGEN_XML}")

    doxybook2 = ensure_doxybook2()
    if api_dir.exists():
        shutil.rmtree(api_dir)
    api_dir.mkdir(parents=True, exist_ok=True)

    log("converting doxygen XML to markdown")
    subprocess.run(
        [
            str(doxybook2),
            "--input",
            str(DOXYGEN_XML),
            "--output",
            str(api_dir),
            "--config",
            str(DOXYBOOK_CONFIG),
        ],
        cwd=ROOT,
        check=True,
    )


def generate_api_docs(*, api_dir: Path | None = None) -> Path:
    target = api_dir or API_DIR
    log("running doxygen")
    result = run_doxygen(warn_as_error=False)
    if result.stdout:
        print(result.stdout, end="", flush=True)
    if result.stderr:
        print(result.stderr, end="", file=sys.stderr, flush=True)
    if result.returncode != 0:
        die(f"doxygen failed with exit code {result.returncode}")

    convert_doxygen_xml(target)
    write_api_index(target)
    log(f"wrote API docs to {target}")
    return target


def _normalize_api_markdown(path: Path) -> str:
    lines: list[str] = []
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.startswith("Updated on "):
            continue
        lines.append(line.rstrip())
    while lines and not lines[-1]:
        lines.pop()
    return "\n".join(lines) + "\n"


def _collect_markdown_files(root: Path) -> dict[Path, str]:
    files: dict[Path, str] = {}
    for path in sorted(root.rglob("*.md")):
        rel = path.relative_to(root)
        files[rel] = _normalize_api_markdown(path)
    return files


def check_api_docs_fresh() -> None:
    log("checking generated API docs are up to date")
    if not API_DIR.is_dir():
        generate_api_docs()
        return

    with tempfile.TemporaryDirectory(prefix="spinach-api-docs-") as tmp:
        temp_api = Path(tmp) / "api"
        generate_api_docs(api_dir=temp_api)

        current = _collect_markdown_files(API_DIR)
        expected = _collect_markdown_files(temp_api)

        missing = sorted(set(expected) - set(current))
        extra = sorted(set(current) - set(expected))
        changed = sorted(
            rel for rel in expected if rel in current and expected[rel] != current[rel]
        )

        if not missing and not extra and not changed:
            log("generated API docs are up to date")
            return

        print("error: generated API docs are stale; run make docs-api", file=sys.stderr)
        if missing:
            print("  missing files:", ", ".join(str(p) for p in missing), file=sys.stderr)
        if extra:
            print("  extra files:", ", ".join(str(p) for p in extra), file=sys.stderr)
        if changed:
            print("  changed files:", ", ".join(str(p) for p in changed), file=sys.stderr)
        raise SystemExit(1)


def check_site_build(zensical: Path) -> None:
    log("building documentation site")
    subprocess.run([str(zensical), "build"], cwd=ROOT, check=True)
    log("site build passed")
