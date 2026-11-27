# Divisor-gap c2: exact certificate replay

Prepublication candidate for the computational supplement to H. Matsunami,
*An Explicit Computer-Assisted Upper Bound for the Quadratic Logarithmic Divisor-Gap Constant* (v0.2, November 2026).

This directory includes the full fixed `C2PATH_V2` compressed certificate,
standalone C++17 exact integer verifier, offline Python replay harness, archived
original Python-result JSON comparators, and a successful execution log.

## Reproduce

Requirements: Python 3.11+, a C++17 compiler supporting signed 128-bit
integers (GCC or Clang on x86-64 Linux), and approximately 300 MB free temporary
space. No network and no legacy archive are required.

```sh
sha256sum -c SHA256SUMS
python3 -O run_replay.py > replay.local.json
```

The replay compiles the C++ verifier with optimization and explicit mandatory
validation, checks fixed input hashes, parses and integrates all 1,259,080
certificate leaves, confirms the exact A/B/U fractions and rejects ten
malformed examples. GCC and Clang tests use the **same mathematical algorithm**.

```
A = 5565525599521087701564905/24480747847196240787800064
B = 1055355009230790003453101/12240373923598120393900032
U = A/(1-B) = 5565525599521087701564905/22370037828734660780893862
U < 0.249 < 0.25
```

Fixed certificate SHA-256:
`b0793e32865fcc91b479239e8248d6827f70d40b0e74ed71d78e0b246aa4fc09`.
The historical result files `data/recurrence_final.json` and
`data/matrix_final.json` contain outputs from the earlier algebraically distinct
Python verifiers. Their source files are **not included** and were not rerun
in this standalone replay. The mathematical lemmas, HK 2025 coupling,
and prior-art survey are separate from the computational verification.

## Data, limitations and citation

The original candidate-search generator is not required to reproduce the bound.
This directory is a candidate **public** verification artifact, but the author
must still approve the publication licenses, assign the release tag and
permanent URL, and publish the manuscript and AI disclosure. No external
mathematical-specialist review or journal peer review has been completed.

The replay package prepared November 21, 2026 has SHA-256
`fc887cdc66e19e27afac585503e4cd7a7d9e52e1a33a7f337f45575fa5528e40`.
This working directory's manifest reflects its own files and differs from the
historical private-review ZIP because the README was updated.
