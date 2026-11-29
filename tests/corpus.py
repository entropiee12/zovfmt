"""Compare the Zov frontend's generated C before and after formatting numbered fixtures."""
from pathlib import Path
import hashlib
import re
import shutil
import subprocess
import sys
import tempfile

compiler = Path(sys.argv[1]).resolve()
fmt = Path(__file__).resolve().parents[1] / "zovfmt"
tests = compiler.parent / "tests"
digest = hashlib.sha256()
count = 0
with tempfile.TemporaryDirectory() as directory:
    root = Path(directory) / "tests"
    shutil.copytree(tests, root)
    for file in sorted(root.glob("[0-9]*.zov")):
        original = file.read_bytes()
        digest.update(file.name.encode() + b"\0" + hashlib.sha256(original).digest())
        flags = ["--test"] if file.stem == "11_test_blocks" else []
        if file.name.startswith("16_freestanding"):
            flags = ["--freestanding"]
        outputs = []
        for iteration in range(2):
            if iteration:
                subprocess.run([fmt, file], check=True)
                subprocess.run([fmt, "--check", file], check=True)
            result = subprocess.run([compiler, *flags, "--emit-c", file], stdout=subprocess.PIPE, check=True)
            # Bounds-check call sites carry source coordinates that layout changes.
            source = re.escape(str(file).encode())
            outputs.append(re.sub(rb'(, "' + source + rb'", )\d+u?, \d+u?\)', rb'\g<1>LINE, COLUMN)', result.stdout))
        if outputs[0] != outputs[1]:
            sys.exit(f"generated C differs for {file.name}")
        count += 1
if not count:
    sys.exit("no numbered compiler fixtures found")
print(f"{count} fixtures passed, input snapshot {digest.hexdigest()}")
