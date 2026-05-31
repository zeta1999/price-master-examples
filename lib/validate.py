#!/usr/bin/env python3
"""
validate.py — standalone tolerant JSON comparison for price-master-examples.

Compares an actual SibeliusSaga output against a recorded expected output,
numbers within relative/absolute tolerance, structure exactly. Non-numeric,
run-dependent keys (timings, gpu name, the echoed inputs) are ignored.

This is intentionally self-contained: it has NO dependency on the Sibelius
source tree. It is the only "engine" shipped in this repo, and it is a
~120-line pure-Python diff, not part of the pricing library.

Usage:
    validate.py ACTUAL.json EXPECTED.json [--rel-tol R] [--abs-tol A]

Exit code 0 == match, 1 == mismatch (with a human-readable diff on stderr).
"""
import argparse
import json
import math
import sys

# Keys whose values change run-to-run or machine-to-machine and therefore
# must never be compared. Matched case-insensitively at any depth.
IGNORE_KEYS = {
    "elapsed_ms", "elapsed", "time_ms", "timestamp", "date", "gpu",
    "backend", "device", "rng",
}


def is_number(x):
    return isinstance(x, (int, float)) and not isinstance(x, bool)


def close(a, b, rel, abs_):
    if math.isnan(a) and math.isnan(b):
        return True
    if math.isinf(a) or math.isinf(b):
        return a == b
    return abs(a - b) <= max(abs_, rel * max(abs(a), abs(b)))


def diff(actual, expected, rel, abs_, path, out):
    # Numbers: tolerant compare.
    if is_number(expected) and is_number(actual):
        if not close(float(actual), float(expected), rel, abs_):
            out.append(f"{path or '<root>'}: {actual} != {expected} "
                       f"(rel>{rel}, abs>{abs_})")
        return
    # Type mismatch.
    if type(expected) is not type(actual) and not (
            is_number(expected) and is_number(actual)):
        out.append(f"{path or '<root>'}: type {type(actual).__name__} != "
                   f"{type(expected).__name__}")
        return
    # Dicts: compare keys present in expected (ignoring run-dependent keys).
    if isinstance(expected, dict):
        for k, ev in expected.items():
            if k.lower() in IGNORE_KEYS:
                continue
            if k not in actual:
                out.append(f"{path}/{k}: missing in actual output")
                continue
            diff(actual[k], ev, rel, abs_, f"{path}/{k}", out)
        return
    # Lists: same length, element-wise.
    if isinstance(expected, list):
        if len(expected) != len(actual):
            out.append(f"{path or '<root>'}: list length {len(actual)} != "
                       f"{len(expected)}")
            return
        for i, (a, e) in enumerate(zip(actual, expected)):
            diff(a, e, rel, abs_, f"{path}[{i}]", out)
        return
    # Strings / bools / null: exact.
    if expected != actual:
        out.append(f"{path or '<root>'}: {actual!r} != {expected!r}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("actual")
    ap.add_argument("expected")
    ap.add_argument("--rel-tol", type=float, default=1e-3)
    ap.add_argument("--abs-tol", type=float, default=1e-6)
    args = ap.parse_args()

    try:
        with open(args.actual) as f:
            actual = json.load(f)
    except (OSError, ValueError) as e:
        print(f"validate: cannot read actual output: {e}", file=sys.stderr)
        return 1
    try:
        with open(args.expected) as f:
            expected = json.load(f)
    except (OSError, ValueError) as e:
        print(f"validate: cannot read expected output: {e}", file=sys.stderr)
        return 1

    out = []
    diff(actual, expected, args.rel_tol, args.abs_tol, "", out)
    if out:
        for line in out[:20]:
            print("  " + line, file=sys.stderr)
        if len(out) > 20:
            print(f"  ... and {len(out) - 20} more", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
