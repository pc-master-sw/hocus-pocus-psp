#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
if [[ -n ${PSPDEV:-} ]]; then
    export PATH="$PSPDEV/bin:$PSPDEV/psp/bin:$PATH"
fi
command -v psp-config >/dev/null || { printf 'Set PSPDEV or add psp-config to PATH.\n' >&2; exit 1; }
export PSPDEV=${PSPDEV:-$(dirname "$(psp-config --psp-prefix)")}
mkdir -p "$root/out/psp"
engine="$root/vendor/hocusnative-pyra"
port="$root/games/hocus-pocus"
build=$(mktemp -d "$root/out/psp/hocus-pocus-XXXXXX")
cp -R "$engine/src" "$build/src"
patch --batch --forward -d "$build" -p1 < "$port/psp.patch"
make -C "$build" -f "$port/psp.mk" PORT_ROOT="$port" -j4
(cd "$build" && sha256sum EBOOT.PBP > SHA256SUMS)
printf 'BUILD_OUTPUT=%s\n' "$build"
