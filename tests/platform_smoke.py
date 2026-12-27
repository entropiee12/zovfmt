"""Exercise an installed or unpacked formatter without POSIX shell features."""
import os
from pathlib import Path
import stat
import subprocess
import sys
from tempfile import TemporaryDirectory
import tomllib

binary = Path(sys.argv[1]).resolve()
repo = Path(__file__).resolve().parents[1]
version = tomllib.loads((repo / "zov.toml").read_text())["package"]["version"]
source = b"fn example()i32={return(1+2);};\n"
expected = b"fn example() i32 = {\n  return (1 + 2);\n};\n"

with TemporaryDirectory(prefix="zovfmt smoke ") as scratch:
    project = Path(scratch).resolve()
    scope = project / "lib" / "std"
    scope.mkdir(parents=True)
    candidate = scope / "examples with spaces.zov"
    candidate.write_bytes(source)
    outside = project / "outside.zov"
    outside.write_bytes(source)
    config = project / "zovfmt.toml"
    config.write_bytes(b'root = "lib/std"\nindent_width = 2\n')

    def run(*args, data=None, status=0):
        result = subprocess.run(
            [binary, *args], cwd=project,
            stdin=subprocess.DEVNULL if data is None else None,
            input=data, capture_output=True, timeout=30,
        )
        assert result.returncode == status, (args, result.returncode, result.stderr)
        return result.stdout

    assert run("--version").strip() == f"zovfmt {version}".encode()
    assert run(data=source) == expected
    run("--check", ".", status=1)
    diff = run("--diff", ".", status=1)
    assert b'+++ "lib/std/examples with spaces.zov"' in diff
    assert b"+  return (1 + 2);" in diff
    assert candidate.read_bytes() == source
    old_inode = project / "original.zov"
    os.link(candidate, old_inode)
    run()
    assert candidate.read_bytes() == expected
    assert old_inode.read_bytes() == source
    assert outside.read_bytes() == source
    run("--check", ".")
    # Also exercise an explicit native path, including Windows separators.
    candidate.write_bytes(source)
    run(str(candidate))
    assert candidate.read_bytes() == expected

    broken = b"fn broken() void = {"
    candidate.write_bytes(broken)
    run(".", status=2)
    assert candidate.read_bytes() == broken
    if os.name == "nt":
        candidate.write_bytes(source)
        candidate.chmod(stat.S_IREAD)
        try:
            run(".", status=2)
            assert candidate.read_bytes() == source
        finally:
            candidate.chmod(stat.S_IREAD | stat.S_IWRITE)
    assert not list(scope.glob(".zovfmt.*"))

print("zovfmt platform smoke passed")
