#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Anemoia's web simulator: firmware/src/dinghy.c compiled to WebAssembly (web/web_host.c stands in for the FM-1),
# then put into one self-contained page: build/web/index.html (open it in a browser, or publish it as is).
# Needs clang with the wasm32 target and wasm-ld (no Emscripten): apt install clang lld
set -e
cd "$(dirname "$0")/.."
mkdir -p build/web
VER="${APP_VER:-$(git describe --always --dirty 2>/dev/null || echo dev)}"
clang --target=wasm32 -O2 -nostdlib -ffreestanding -Wall -Wno-unused-function \
    -DDINGHY_HOST -DDINGHY_WEB -DAPP_VER="\"$VER\"" -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
    -Wl,--no-entry -Wl,--export-memory -Wl,-z,stack-size=262144 -o build/web/anemoia.wasm firmware/src/dinghy.c
python3 - "$VER" <<'PY'
import base64, sys
wasm = base64.b64encode(open("build/web/anemoia.wasm", "rb").read()).decode()
page = open("web/index.template.html").read().replace("__WASM__", wasm).replace("__VERSION__", sys.argv[1])
open("build/web/index.html", "w").write(page)
print("build/web/index.html", len(page) // 1024, "KB")
PY
