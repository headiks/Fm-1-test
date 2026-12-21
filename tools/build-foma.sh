#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"
PIN=885100f027356014b42a1d9c7d9902eb3ac41801
mkdir -p build
if [ ! -d build/foma/.git ]; then git clone https://github.com/konsumer/foma.git build/foma; fi
cd build/foma
git fetch origin "$PIN"
git checkout --detach "$PIN"
git reset --hard "$PIN"
rm -f src/*.c src/*.h
cp "$ROOT"/src/* src/
cp "$ROOT/firmware.json" .
# Record full source revision and notices with any local build.
FOMA_IMAGE="${FOMA_IMAGE:-konsumer/foma-toolchain@sha256:722764b0fa28f2e19b53a001acc5b9c26af026b53c9b59ec89e4c078780bd42b}" ./fm1 build
test -s build/web/firmware.wasm
test -s build/web/firmware.fwsc
sha256sum build/web/firmware.fwsc
