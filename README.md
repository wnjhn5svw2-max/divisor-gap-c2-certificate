# Divisor-gap c2: exact certificate replay

Version **1.0.0** of the computational supplement to H. Matsunami,
*An Explicit Computer-Assisted Upper Bound for the Quadratic Logarithmic Divisor-Gap Constant*.

This is the first release version of the computational artifact, prepared for
the Git tag `v1.0.0`. The artifact version and manuscript version are separate.
A release tag does not imply journal acceptance, human expert review, or a
formal proof-assistant certification.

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
This artifact is version `1.0.0`. Cite the Git tag `v1.0.0` and its exact
commit identifier once the release is published. The manuscript is distributed
separately; no manuscript publication identifier or DOI is claimed here.
No external human mathematical-specialist review or formal journal peer review
has been completed. Novelty has not been conclusively established.

This research and the reproducibility materials were developed with substantial
AI assistance under human direction, including mathematical exploration,
proof strategies, certificate generation, verifier implementation, and
preparation of the manuscript. AI-assisted verification is not a substitute
for human expert review. The replay verifies the finite computational
certificate, not the entire analytic argument or its novelty.

## License scope

The following terms apply only to material for which H. Matsunami has the
rights necessary to grant the stated permissions:

- **MIT**: the verifier (`src/`), replay script (`run_replay.py`), and the
  associated original repository documentation and configuration files.
  See [LICENSE](LICENSE).
- **CC0 1.0 Universal**: the computational certificate, archived result
  JSON files (`data/`), and replay records (`logs/`). See
  [LICENSE-CC0-1.0.txt](LICENSE-CC0-1.0.txt) and the
  [official CC0 legal code](https://creativecommons.org/publicdomain/zero/1.0/legalcode).

The MIT license does not apply to the CC0 material. The license texts
retain their own status; third-party material and rights not held by the
licensor are not relicensed. This notice does not assert exclusive copyright
in mathematical facts, numerical values, or AI-generated material that may
not be copyrightable.

Please cite the corresponding manuscript and the exact tagged artifact
version in scholarly work; this request does not add a legal condition to
CC0 or the MIT license. See [CITATION.cff](CITATION.cff).

The manuscript and technical supplement are not part of this repository.
Their intended publication license is CC BY 4.0, subject to the author's
separate publication decision and the terms of the chosen publication platform.

The historical private-review replay package prepared November 21, 2026 has SHA-256
`fc887cdc66e19e27afac585503e4cd7a7d9e52e1a33a7f337f45575fa5528e40`.
This working directory's manifest reflects its own files and differs from the
historical private-review ZIP because the documentation and release metadata
were updated. The certificate, verifier, replay script, archived result files
and historical execution log are unchanged from `0.2.1-rc`.
