#!/usr/bin/env python3
"""Conservatively classify changed paths for formatter CI."""
import os
import subprocess
import sys


def classify(paths):
    # Skip only when every changed path is known to be documentation-only.
    documentation = {"README.md", "SPEC.md", "LICENSE", ".github/pull_request_template.md"}
    for path in paths:
        if not path or path.startswith("/") or ".." in path.split("/"):
            return True
        if path in documentation or (path.startswith("docs/") and path.endswith(".md")):
            continue
        return True
    return not paths


def parse_name_status(data):
    result = data.split(b"\0")
    paths, i = [], 0
    while i < len(result) and result[i]:
        status = result[i].decode("ascii", "strict")
        i += 1
        count = 2 if status[:1] in ("R", "C") else 1
        if status[:1] not in ("A", "M", "D", "T", "U", "R", "C"):
            raise ValueError("unknown git status")
        for _ in range(count):
            path = result[i].decode("utf-8", "strict")
            i += 1
            if not path:
                raise ValueError("truncated or empty path in diff")
            paths.append(path)
    if not paths:
        raise ValueError("empty or unparseable diff")
    return paths


def changed_paths(base, head):
    subprocess.run(["git", "fetch", "--no-tags", "origin", base, head], check=True)
    result = subprocess.run(
        ["git", "diff", "--name-status", "-z", "--find-renames", "--find-copies", base, head, "--"],
        check=True, stdout=subprocess.PIPE,
    ).stdout
    return parse_name_status(result)


if __name__ == "__main__":
    try:
        if os.environ.get("GITHUB_EVENT_NAME") != "pull_request":
            print("true")
            raise SystemExit(0)
        base = os.environ.get("BASE_SHA", "")
        head = os.environ.get("HEAD_SHA", "")
        if not base or not head:
            raise ValueError("missing base/head SHA")
        print("true" if classify(changed_paths(base, head)) else "false")
    except Exception as exc:
        print(f"change classification failed; running full CI: {exc}", file=sys.stderr)
        print("true")
