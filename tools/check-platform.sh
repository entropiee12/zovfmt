#!/usr/bin/env bash
set -euo pipefail

target=$1
compiler=$2
python=$3
suffix=
if [[ "$target" == windows-* ]]; then
    suffix=.exe
fi

"$python" - "$target" <<'PYCODE'
import platform
import sys

os_name = {"Darwin": "macos", "Linux": "linux", "Windows": "windows"}[platform.system()]
cpu = platform.machine().lower()
arch = {"amd64": "x86_64", "arm64": "aarch64"}.get(cpu, cpu)
actual = f"{os_name}-{arch}"
if actual != sys.argv[1]:
    sys.exit(f"Expected {sys.argv[1]}, got {actual}")
PYCODE

export ZOV="$compiler"
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
prefix="$scratch/install prefix"
"$compiler" pkg install . --prefix "$prefix"
formatter="$prefix/bin/zovfmt$suffix"
syntax_input="$scratch/syntax input.zov"
syntax_v1_output="$scratch/syntax v1 report.txt"
syntax_output="$scratch/syntax report.txt"
compiler_dir=$(cd "$(dirname "$compiler")" && pwd)
cp "$compiler_dir/tests/08_println_chain.zov" "$syntax_input"
"$compiler" syntax --view-v1 --input "$syntax_input" --output "$syntax_v1_output"
grep -qx 'ZOV-SYNTAX 1' "$syntax_v1_output"
grep -qx 'OK' "$syntax_v1_output"
"$compiler" syntax --view-v2 --input "$syntax_input" --output "$syntax_output"
grep -qx 'ZOV-SYNTAX 2' "$syntax_output"
grep -qx 'OK' "$syntax_output"
"$python" tests/platform_smoke.py "$formatter"

if [[ "$target" != windows-* ]]; then
    # Keep POSIX mode and write-failure checks in the Unix matrix.
    ZOVFMT="$formatter" sh tests/smoke.sh
fi

"$python" tests/corpus.py "$compiler" "$formatter"

mkdir -p dist "$scratch/stage/bin" "$scratch/stage/share/licenses/zovfmt" "$scratch/unpacked"
cp "$formatter" "$scratch/stage/bin/zovfmt$suffix"
cp LICENSE "$scratch/stage/share/licenses/zovfmt/LICENSE"
tar -czf "dist/zovfmt-$target.tar.gz" -C "$scratch/stage" bin share
tar -xzf "dist/zovfmt-$target.tar.gz" -C "$scratch/unpacked"
test -f "$scratch/unpacked/share/licenses/zovfmt/LICENSE"
"$python" tests/platform_smoke.py "$scratch/unpacked/bin/zovfmt$suffix"
