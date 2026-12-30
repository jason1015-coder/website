#!/usr/bin/env bash
# Build the developer profile with Press.
#
# `rho build` compiles pressSRC/main.pressl together with the C WASI guest in
# guest/ (string + WASI file I/O) and links ./press. Running ./press emits the
# static site into dist/client/.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"

export PRESS_SITE_ROOT="$root"
export PRESS_RHO_HOME="${PRESS_RHO_HOME:-$root/.rho}"
base="${PRESS_BASE:-/}"

mkdir -p dist/client "$PRESS_RHO_HOME"
printf '%s' "$base" > "$PRESS_RHO_HOME/base.txt"

# Always refresh the guest source in the sandbox: rho skips the install
# command when a library is already recorded in the environment manifest.
rm -rf "$PRESS_RHO_HOME/c"
mkdir -p "$PRESS_RHO_HOME/c"

rho build
./press

# Public assets (images, fonts, favicon) are copied verbatim.
cp -r public/. dist/client/

# GitHub Pages serves 404.html for unknown paths; index.html is already
# written by the Press program as 404.html.
node scripts/postbuild.mjs
