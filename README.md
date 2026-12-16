# Multi-party sample alignment (fourth work)

Native research implementation of the protocol specified in the supplied
English `main.tex`, for m >= 3 parties. It supports:

- Intersection: X1 intersect ... intersect Xm.
- Difference: (X1 intersect ... intersect X(m-1)) minus Xm.

Each party runs in a separate C++ process and reads its own input file.
Python generates synthetic inputs, launches processes, records measurements,
and checks the final output independently after the native execution.

## Build and run with Docker

Use Docker Desktop with the Linux backend, or Docker Engine on Linux.
The dependency source archives are included and the base image is pinned.

```sh
git clone https://github.com/mpc-anon/fourth-work-sample-alignment.git
cd fourth-work-sample-alignment
docker build -t fourth-align:research .
docker run --rm fourth-align:research -m unittest discover -s tests -v
mkdir -p results
docker run --rm -v "$PWD/results:/results" fourth-align:research -m alignbench.run --parties 4 --size 64 --mode intersection --output /results/m4-intersection
docker run --rm -v "$PWD/results:/results" fourth-align:research -m alignbench.run --parties 4 --size 64 --mode difference --output /results/m4-difference
```

On Windows PowerShell, use this bind-mount form:

```powershell
New-Item -ItemType Directory -Force results | Out-Null
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" fourth-align:research -m alignbench.run --parties 4 --size 64 --mode difference --output /results/m4-difference
```

A complete build, native boundary regression tests and repeated pilot timing
runs can be launched with `scripts/build-and-test.ps1` on Windows.

Run repeated measurements directly:

```sh
docker run --rm -v "$PWD/results:/results" fourth-align:research -m alignbench.suite --output /results/pilot --parties 3 4 5 --sizes 16 64 256 --repetitions 3
```

Every execution uses a new directory containing configuration, input and
binary fingerprints, native role logs, phase timings, transmitted/received
bytes, per-role peak RSS, P1 output and exact-output verification. Existing
records are never overwritten. Fresh base OT setup is included in timings.
Cryptographic randomness comes from OS entropy, independently of public
dataset seeds. Socket byte counts exclude TCP/IP framing.

## Protocol and implementation map

| English manuscript step | Concrete implementation |
|---|---|
| Offline randomized labels | P1 generates independent 128-bit labels |
| Correlated OKVS | Baxos plus an independent GF128 column; D2 and PRG seed shares |
| Local refresh and aggregation | P2 through P(m-1) refresh locally; P2 aggregates |
| Label membership | Domain-separated batched RsOPPRF |
| Membership in Xm | RsOPPRF for intersection queries |
| Non-membership in Xm | RsOPPRF/GMW bssPMT followed by IKNP ROT |
| Output recovery | Secure GMW zero test between P1/P2; only P1 opens result bits |

The output recovery is an explicit refinement of the manuscript. Sending
raw sender shares to P1, as written in the manuscript, exposes intermediate
predicates. Here Pm transfers its share to P2; P1 and P2 securely test the
combined residual. See [protocol review](docs/PROTOCOL_REVIEW.md).
This refinement still needs a complete joint-view simulation proof.

The current `literal` batching profile materializes every sender key for
every candidate. Its programming cost is O(n1*(n2+nm)); chunking bounds
memory, not total work. It does not demonstrate the manuscript's assumed
linear batched-primitive complexity. No optimized profile is silently
substituted. All arithmetic uses GF(2^128), where addition is XOR.

## Repository layout

| Directory | Purpose |
|---|---|
| `native/` | Multi-party protocol and concrete cryptographic wrappers |
| `alignbench/` | Dataset generation, native runner and repeated measurements |
| `tests/` | Dataset, privacy-regression and native integration tests |
| `scripts/` | Reproducible build and dependency compatibility patches |
| `vendor/` | Pinned upstream source archives with original licenses |
| `docs/` | Protocol review, experiment design and validation status |
| `evidence/` | Recorded checks; no imported three-party timing results |
| `results/` | Local execution records, excluded from Git |

The structure follows [PUPSI](https://github.com/mpc-anon/PUPSI). Primitive
wrappers, dependency adaptations and the uniform-fiber OKVS implementation
are derived from the user-provided
[three-party artifact](https://github.com/mpc-anon/three-party-sample-alignment)
at reference commit `5ccb2ea`; the multi-party orchestration and harness are
new. Exact dependency versions and archive hashes appear in `manifest.json`.
The manuscript and identifying author information are not included.

## Validation and scope

[Recorded results](docs/RESULTS.md) contain 110 verified native executions:
56 boundary/chunking cases and 54 repeated pilot measurements. All eight test
methods passed without skips; all outputs were exact and traffic balanced.
[Validation status](docs/VALIDATION_STATUS.md) describes scope and limits. CI
builds the Docker image and runs genuine native cryptography. Passing output tests is not a
privacy proof. No timing results are fabricated or copied from references.

The intended analysis is static semi-honest, with no corruption set containing
both P1 and P2. Its full proof, including the reconstruction refinement,
remains work to be reviewed. Encoding/rank, observable-abort, independent
random-oracle and subprotocol assumptions are retained. Local TCP is
unauthenticated; deployment requires confidential authenticated channels.
Same-machine party processes do not provide OS-enforced input isolation.
This is a research prototype, not an audited deployment library. Federated
model training is outside this artifact.
