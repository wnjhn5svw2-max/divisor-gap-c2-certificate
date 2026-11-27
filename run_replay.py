#!/usr/bin/env python3
"""Build the independent verifier and replay the fixed certificate offline."""
import argparse
from datetime import datetime, timezone
from fractions import Fraction
import gzip
import hashlib
import json
import os
from pathlib import Path
import platform
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parent
INPUTS = {
    "c2_certificate.txt.gz": (37441710, "b0793e32865fcc91b479239e8248d6827f70d40b0e74ed71d78e0b246aa4fc09"),
    "matrix_final.json": (846, "a4b6973fdc6fee5f3760b7e570f804e729200f774597cdcd9232b67ba04f633a"),
    "recurrence_final.json": (2250, "78304d83a9f2c7e49b7bc70b1b6643e277b3d2f6f0bfa55c91256ad9f8d696db"),
}
NEGATIVE = {
    "header": (b"C2PATH_V1 6\n", "wrong header"),
    "invalid_split": (b"C2PATH_V2 6\nS 6\n", "invalid split"),
    "truncated": (b"C2PATH_V2 6\nS 0\nL 2 0 127\n", "truncated partition"),
    "out_of_range": (b"C2PATH_V2 6\nL 3 0 128 127\n", "path vertex out of range"),
    "bad_endpoint": (b"C2PATH_V2 6\nL 2 1 127\n", "bad path endpoints"),
    "exact_at_root": (b"C2PATH_V2 6\nE\n", "unexpected exact cell geometry"),
    "exact_at_left": (b"C2PATH_V2 6\nS 0\nE\n", "unexpected exact cell geometry"),
    "trailing_node": (b"C2PATH_V2 6\nS 0\nL 2 0 127\nE\nL 2 0 127\n", "trailing data"),
    "noncanonical_integer": (b"C2PATH_V2 6\nL 2 0 +127\n", "unsigned decimal token required"),
    "oversized_line": (b"C2PATH_V2 6\n" + b"L" * 701 + b"\n", "overlong line or input error"),
}


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default=os.environ.get("CXX", "g++"),
                        help="C++ compiler executable (default: CXX or g++)")
    args = parser.parse_args()
    started = datetime.now(timezone.utc)
    t = time.monotonic()
    found = {}
    for name, (size, digest) in INPUTS.items():
        path = ROOT / "data" / name
        require(path.stat().st_size == size, f"{name}: size mismatch")
        with path.open("rb") as src:
            found[name] = hashlib.file_digest(src, "sha256").hexdigest()
        require(found[name] == digest, f"{name}: SHA-256 mismatch")

    archived = json.loads((ROOT / "data/recurrence_final.json").read_text())
    matrix = json.loads((ROOT / "data/matrix_final.json").read_text())
    flags = ["-std=c++17", "-O3", "-DNDEBUG"]
    version = subprocess.check_output([args.compiler, "--version"], timeout=10, text=True).splitlines()[0]
    with tempfile.TemporaryDirectory(prefix="c2-replay-") as tmp:
        exe = Path(tmp) / "verifier"
        subprocess.run([args.compiler, *flags, str(ROOT / "src/verifier.cc"), "-o", str(exe)],
                       check=True, timeout=120)
        rejected = {}
        for name, (payload, reason) in NEGATIVE.items():
            p = subprocess.run([exe], input=payload, capture_output=True, timeout=10)
            require(p.returncode == 2 and p.stdout == b"" and reason in p.stderr.decode(), f"negative test failed: {name}")
            rejected[name] = p.stderr.decode().strip()

        count = 0
        # Temporary disk buffer bounds decompression and permits a firm verifier timeout.
        with tempfile.TemporaryFile(dir=tmp) as data:
            with gzip.open(ROOT / "data/c2_certificate.txt.gz", "rb") as src:
                while block := src.read(1 << 20):
                    count += len(block)
                    require(count <= 260691493, "uncompressed certificate exceeds expected size")
                    data.write(block)
            require(count == 260691493, "unexpected uncompressed certificate size")
            data.seek(0)
            p = subprocess.run([exe], stdin=data, capture_output=True, timeout=120)
            require(p.returncode == 0, p.stderr.decode())
            require(not p.stderr, "unexpected successful verifier stderr")
            a_num, b_num, d = (int(x) for x in p.stdout.split())

    a, b = Fraction(a_num, d), Fraction(b_num, d)
    values = {"A": a, "B": b, "U_recursive": a / (1 - b), "U_one_step": a + b / 2,
              "U_four_iterations_from_one": a * sum(b ** i for i in range(4)) + b ** 4}
    for name, value in values.items():
        ref = archived[name]
        require(value == Fraction(int(ref["numerator"]), int(ref["denominator"])), f"recurrence mismatch: {name}")
        if name in matrix:
            require(value == Fraction(matrix[name]), f"matrix mismatch: {name}")
    require(values["U_recursive"] < Fraction(249, 1000) < Fraction(1, 4), "recursive bound check failed")
    require(values["U_four_iterations_from_one"] < Fraction(249, 1000), "finite iteration check failed")
    print(json.dumps({
        "status": "PASS",
        "started_utc": started.isoformat(),
        "finished_utc": datetime.now(timezone.utc).isoformat(),
        "elapsed_seconds": time.monotonic() - t,
        "platform": {"system": platform.system(), "architecture": platform.machine(),
                     "python": platform.python_version(), "python_optimized": not __debug__,
                     "compiler_version": version, "compiler_flags": flags},
        "sha256": found,
        "uncompressed_payload_bytes": count,
        "fixed_statistics_checked_by_verifier": {
            "leaves": 1259080, "path_edges": 77187941, "residual_edges": 22185035,
            "analytic_cells": 1, "max_total_depth": 26, "max_coordinate_depths": [10, 9, 8, 7, 7, 6],
        },
        "negative_tests": rejected,
        "matched_archived_exact_values": True,
        "raw_integration": {"A_numerator": a_num, "B_numerator": b_num, "common_denominator": d},
        "exact_values": {name: str(value) for name, value in values.items()},
        "recursive_lt_0_249_and_one_quarter": True,
        "four_iterations_lt_0_249": True,
        "one_step_lt_one_quarter": values["U_one_step"] < Fraction(1, 4),
    }, indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
