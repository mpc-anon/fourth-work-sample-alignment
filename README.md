# Work4: multi-party sample alignment

This repository runs two private set queries for three or more parties:

- Intersection: `X1 intersect ... intersect Xm`.
- Difference: `(X1 intersect ... intersect X(m-1)) minus Xm`.

Each party is a separate C++ process. P1 receives the result. The Python
runner prepares synthetic data, starts the parties and checks their output
after they finish. The native code uses Baxos, RsOPPRF, GMW and IKNP ROT.

The reader check and all four profiles passed Docker validation. The
[published collection](docs/RESULTS.md) contains 660 verified native executions.

## Start here

| If you want to... | Read |
|---|---|
| Build the container and try one small example | [Docker setup](docs/SETUP.md) |
| See how the repository fits together | [Visual guide](docs/VISUAL_GUIDE.md) |
| Follow the C++ protocol | [Code guide](docs/CODE_GUIDE.md) |
| Choose an execution profile or dataset | [Configuration](docs/CONFIGURATION.md) |
| Understand what was moved or parallelized | [Optimization notes](docs/OPTIMIZATION.md) |
| Inspect recorded measurements | [Results](docs/RESULTS.md) and [validation status](docs/VALIDATION_STATUS.md) |

## A first run on Windows

Start Docker Desktop with a Linux engine, then open a normal PowerShell:

```powershell
git clone https://github.com/mpc-anon/fourth-work-sample-alignment.git
cd fourth-work-sample-alignment
powershell -File scripts/reproduce.ps1 -Stage Quick
```

The quick check builds the image and runs both queries with four parties,
using the baseline and optimized profiles. Each query should return two
identifiers. A successful run ends with `passed: true` in `complete.json`
and an independent `verification.json`. Both files stay under `results/`.

For Linux commands and manual Docker commands, use [the setup guide](docs/SETUP.md).
Readers need Git and Docker; they do not need Codex or GitHub Actions.

## What the profiles change

| Profile | Execution |
|---|---|
| `baseline` | The label test and last-party predicate run in sequence. |
| `parallel` | The last-party predicate overlaps correlated OKVS work and the label test. |
| `precomputed` | Also prepares fresh random-choice ROT while bssPMT runs, then corrects the choices. |
| `optimized` | Also builds large programming lists in parallel and opens only the required party connections. |

The input sets, query and output rule stay the same. Every branch has its own
PRNG and socket. Preprocessing remains part of the full execution time; OT
material is fresh for each run. The [protocol map](docs/CODE_GUIDE.md#protocol-map)
separates these scheduling changes from the secure reconstruction refinement.

## Source and evidence

`native/` contains the protocol; `alignbench/` contains its Python runner.
`tests/` covers datasets, algebraic regressions and native boundary cases.
`scripts/` contains reader checks and record verification. `evidence/` holds
published runs, while `results/` is for your own runs and is excluded from Git.

The literal batching backend still programs every sender key for every
candidate. Parallelism changes scheduling and constants; it does not remove
that quadratic programming work. See [protocol review](docs/PROTOCOL_REVIEW.md)
for the reconstruction change and security assumptions. Local TCP requires
confidential authenticated channels before use outside this benchmark.

The layout follows [PUPSI](https://github.com/mpc-anon/PUPSI). Primitive
wrappers and dependency patches come from the user-provided
[three-party artifact](https://github.com/mpc-anon/three-party-sample-alignment)
at `5ccb2ea`. The multi-party coordinator, profiles and runner are maintained
here. Dependency versions and archive hashes are in [manifest.json](manifest.json).

## Large unbalanced inputs

The [large-sender pilot](docs/UNBALANCED.md) measures eight candidates against two sender sets of up to 1,048,576 identifiers. The pilot documentation links the workflow, summary and verified raw archives.

## Large-sender scaling

The [large-sender study](docs/LARGE-SENDER-SCALING.md) compares three, five and ten parties across sender sizes up to 1,048,576 identifiers. Its records include both execution profiles and both queries.

## Audit workload ablations

The [audit studies](docs/AUDIT-WORKLOADS.md) separate profile changes and vary the shortlist size. They include 200 matched native runs with raw records and verification.
