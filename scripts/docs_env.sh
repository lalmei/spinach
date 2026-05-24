#!/usr/bin/env bash
# Shared environment for Spinach documentation scripts.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
export ROOT
export PYTHONPATH="${ROOT}${PYTHONPATH:+:${PYTHONPATH}}"
export PYTHON="${PYTHON:-$(command -v python3.12 || command -v python3.11 || command -v python3.10 || command -v python3)}"
export DOCS_VENV="${DOCS_VENV:-${ROOT}/.venv-docs}"
export ZENSICAL="${ZENSICAL:-${DOCS_VENV}/bin/zensical}"
