# Work4 at a glance

Start with the reader check, then follow the links into the code. The diagrams
describe the implementation; performance comes from the recorded runs.

```mermaid
mindmap
  root((Work4))
    Understand
      Two set queries
      Readable input example
      Protocol to code map
    Reproduce
      Git and Linux Docker
      Build image
      Quick acceptance
      Native boundary tests
    Execute
      Correlated OKVS
      Label membership
      Last party membership
      Secure output at P1
    Optimize
      Independent branches
      Fresh ROT preprocessing
      Parallel key generation
      Required connections
    Inspect
      Exact outputs
      Role logs
      Source fingerprints
      Matched input measurements
```

## From download to a checked result

```mermaid
flowchart TD
    A[Clone repository] --> B[Build Docker image]
    B --> C[Run reader_check.py]
    C --> D[Read complete.json]
    D --> E[Run verify_evidence.py]
    E --> F{Choose next step}
    F --> G[Follow the C++ code]
    F --> H[Run boundary tests]
    F --> I[Run randomized optimization comparison]
    I --> J[Read raw records and summary.csv]
```

| Step | File |
|---|---|
| Build and first run | [SETUP.md](SETUP.md) |
| Tiny input/output example | [readable demo](../examples/readable-demo/README.md) |
| Reader acceptance | [reader_check.py](../scripts/reader_check.py) |
| Launch and output checking | [run.py](../alignbench/run.py) |
| Independent record verification | [verify_evidence.py](../scripts/verify_evidence.py) |
| Profile comparison | [ablation.py](../alignbench/ablation.py) |

## Protocol dependencies

```mermaid
flowchart LR
    A[P1 labels and correlated shares] --> B[Ordinary parties refresh OKVS]
    B --> C[P2 aggregates and decodes labels]
    C --> D[P1 and P2 test label membership]
    X[Private inputs at P1 and Pm] --> E[Last party predicate]
    E --> F[Pm sends its residual to P2]
    D --> G[P1 and P2 run secure zero test]
    F --> G
    G --> H[Only P1 opens final result bits]
```

The two paths meet at the secure zero test. In the parallel profiles the
last-party path can start while the OKVS path is still running.

## Difference query with prepared ROT

```mermaid
flowchart LR
    A[Fresh seed on each role] --> B[Random choice ROT on its own channel]
    A --> C[bssPMT on the predicate channel]
    B --> D[Wait for both branches]
    C --> D
    D --> E[Send masked choice correction]
    E --> F[Form nonmembership residual shares]
```

The prepared ROT belongs to one execution and is consumed once. Its setup,
traffic and correction are included in the recorded full-execution cost.
See [optimization notes](OPTIMIZATION.md) for the bit equations and profile
boundaries.
