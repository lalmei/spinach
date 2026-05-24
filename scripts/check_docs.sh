#!/usr/bin/env bash
set -euo pipefail

# shellcheck source=scripts/docs_env.sh
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/docs_env.sh"

if [[ ! -x "${ZENSICAL}" ]]; then
  echo "error: zensical not found at ${ZENSICAL}; run make ensure-docs first" >&2
  exit 1
fi

exec "${PYTHON}" -m spinach_docs check-site --zensical "${ZENSICAL}" "$@"
