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
compiler_dir=$(cd "$(dirname "$compiler")" && pwd)
"$python" - "$compiler" "$compiler_dir/tests/08_println_chain.zov" "$scratch" <<'PYCODE'
import re
import subprocess
import sys
from pathlib import Path

compiler = Path(sys.argv[1]).resolve()
fixture = Path(sys.argv[2]).read_text(encoding="utf-8")
scratch = Path(sys.argv[3])
starts = list(re.finditer(r"(?m)^(?:export\s+)?(?:use|type|fn|test)\b", fixture))
if not starts:
    sys.exit("syntax fixture has no top-level declarations")

for index, start in enumerate(starts):
    end = starts[index + 1].start() if index + 1 < len(starts) else len(fixture)
    source = scratch / f"syntax input {index + 1}.zov"
    source.write_text(fixture[:end], encoding="utf-8")
    for version in ("--view-v1", "--view-v2"):
        report = scratch / f"syntax report {index + 1} {version[-1]}.txt"
        result = subprocess.run(
            [compiler, "syntax", version, "--input", source, "--output", report],
            capture_output=True, text=True,
        )
        if result.returncode:
            sys.exit(
                f"{version} failed at declaration prefix {index + 1} "
                f"(status {result.returncode}): {result.stderr.strip()}"
            )
        records = report.read_text(encoding="utf-8").splitlines()
        expected = "ZOV-SYNTAX 1" if version == "--view-v1" else "ZOV-SYNTAX 2"
        if not records or records[0] != expected or records[-1] != "OK":
            sys.exit(f"{version} produced an incomplete report at prefix {index + 1}")
    print(f"syntax v1/v2 prefix {index + 1} passed", flush=True)
PYCODE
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
tar -xzf "dist/zovfmt-$target.tar.gz" -C "$scratch/stage" bin share
test -f "$scratch/unpacked/share/licenses/zovfmt/LICENSE"
"$python" tests/platform_smoke.py "$scratch/unpacked/bin/zovfmt$suffix"
