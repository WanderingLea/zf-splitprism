#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
test -f src/zf_splitprism_stub.h || { echo "Build the module first" >&2; exit 1; }
for suite in controller trace prefs gate flow tracking loupe render; do
    clang -O2 -fsanitize=address,undefined -fno-sanitize-recover=all -Ideps/Fenestra/include "tests/test_${suite}.c" -o "build/test_${suite}"
    "build/test_${suite}"
done
python3 tests/test_decode.py
