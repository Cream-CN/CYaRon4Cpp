#!/usr/bin/env python3
"""Run random_probe.cpp and random_probe.py over several seeds and compare.

Usage:
    python3 tools/conformance/random_check.py [--cxx g++] [--cyaron /path/to/cyaron]

--cyaron points at a checkout of luogu-dev/cyaron (git HEAD, which has
cyaron/query.py); it is prepended to PYTHONPATH for the Python probe.
"""
import argparse
import os
import subprocess
import sys
import tempfile

SEEDS = [
    "",
    "42",
    "pinkrabbit",
    "中文种子",
    "a-b_c",
    "0",
    "hello world",
    "seed:with:colons",
    "x y\tz",
    "a" * 128,       # string seeds: multi-block SHA-512 and 56/64/128-byte boundaries
    "中文" * 20,
]
# Upstream expands these with xeger's private unseeded Random(), so the text
# itself cannot match; random_probe checks that the global stream still does.
UNCHECKED_VALUES = {"regex.regular", "regex.regular_list"}


def split_blocks(text):
    blocks = {}
    current = None
    for line in text.split("\n"):
        if line.startswith("[") and line.endswith("]"):
            current = line[1:-1]
            blocks[current] = []
        elif current is not None:
            blocks[current].append(line)
    return blocks


def main():
    repo = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    parser = argparse.ArgumentParser()
    parser.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    parser.add_argument("--cyaron", default=None)
    args = parser.parse_args()

    env = dict(os.environ)
    if args.cyaron:
        env["PYTHONPATH"] = args.cyaron + os.pathsep + env.get("PYTHONPATH", "")

    with tempfile.TemporaryDirectory() as tmp:
        binary = os.path.join(tmp, "random_probe")
        subprocess.run(
            [args.cxx, "-std=c++20", "-O2", "-I", os.path.join(repo, "include"),
             os.path.join(repo, "tools", "conformance", "random_probe.cpp"), "-o", binary],
            check=True,
        )
        for seed in SEEDS:
            cpp = subprocess.run([binary, seed], check=True, capture_output=True).stdout.decode("utf-8")
            py = subprocess.run(
                [sys.executable, os.path.join(repo, "tools", "conformance", "random_probe.py"), seed],
                check=True, capture_output=True, env=env,
            ).stdout.decode("utf-8")
            a, b = split_blocks(cpp), split_blocks(py)
            ok = list(a) == list(b)
            detail = ""
            if not ok:
                detail = "section list differs"
            else:
                for name in a:
                    if name in UNCHECKED_VALUES:
                        if not a[name][0] or not b[name][0]:
                            ok, detail = False, name + " is empty"
                        continue
                    if a[name] != b[name]:
                        ok = False
                        detail = "block %s differs: cpp=%r py=%r" % (name, a[name][:2], b[name][:2])
                        break
            print("seed=%-20r %s%s" % (seed, "OK" if ok else "FAIL", "" if ok else " (" + detail + ")"))
            if not ok:
                return 1
    print("all %d seeds match (%d blocks each)" % (len(SEEDS), len(a)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
