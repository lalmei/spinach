#!/usr/bin/env bash
set -euo pipefail

# shellcheck source=scripts/docs_env.sh
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/docs_env.sh"

exec "${PYTHON}" -m spinach_docs generate-api "$@"
