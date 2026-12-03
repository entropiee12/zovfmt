"""Compare the Zov frontend's generated C before and after formatting compiler and formatter fixtures."""
from pathlib import Path
import hashlib
import os
import re
import shutil
import subprocess
import sys
import tempfile

compiler = Path(sys.argv[1]).resolve()
repo = Path(__file__).resolve().parents[1]
default_fmt = repo / ("zovfmt.exe" if os.name == "nt" else "zovfmt")
fmt = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else default_fmt
tests = compiler.parent / "tests"
digest = hashlib.sha256()
count = 0
with tempfile.TemporaryDirectory() as directory:
    root = Path(directory) / "tests"
    shutil.copytree(tests, root)
    compiler_fixtures = sorted(root.glob("[0-9]*.zov"))
    if not compiler_fixtures:
        sys.exit("no numbered compiler fixtures found")
    focused_root = root / "formatter"
    shutil.copytree(repo / "tests" / "differential", focused_root)
    focused_fixtures = sorted(focused_root.glob("*.zov"))
    for file in compiler_fixtures + focused_fixtures:
        original = file.read_bytes()
        digest.update(file.relative_to(root).as_posix().encode() + b"\0" + hashlib.sha256(original).digest())
        flags = ["--test"] if file.stem == "11_test_blocks" else []
        if file.name.startswith("16_freestanding"):
            flags = ["--freestanding"]
        outputs = []
        for iteration in range(2):
            if iteration:
                subprocess.run([fmt, file], check=True)
                subprocess.run([fmt, "--check", file], check=True)
            result = subprocess.run([compiler, *flags, "--emit-c", file.as_posix()], stdout=subprocess.PIPE, check=True)
            # Runtime diagnostics carry source coordinates that layout changes.
            source = re.escape(file.as_posix().encode())
            outputs.append(re.sub(rb'(, "' + source + rb'", )\d+u?, \d+u?\)', rb'\g<1>LINE, COLUMN)', result.stdout))
        if outputs[0] != outputs[1]:
            sys.exit(f"generated C differs for {file.name}")
        count += 1
print(f"{count} fixtures passed, input snapshot {digest.hexdigest()}")
