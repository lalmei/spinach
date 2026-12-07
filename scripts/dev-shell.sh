#!/usr/bin/env bash
set -euo pipefail

image="${SPINACH_DEV_IMAGE:-spinach-dev}"
repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if ! docker image inspect "${image}" >/dev/null 2>&1; then
  docker build -f "${repo_root}/Dockerfile.dev" -t "${image}" "${repo_root}"
fi

docker run --rm -it \
  -v "${repo_root}":/workspaces/spinach \
  -w /workspaces/spinach \
  "${image}" bash
