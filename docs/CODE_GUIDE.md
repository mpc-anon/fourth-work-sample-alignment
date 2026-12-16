# Follow the code

Start at `alignbench.run.run_case`. It writes one input file per party,
launches the native executable and waits for all parties to exit. The set
oracle runs afterward. It checks the result; it never supplies an answer to
a running native role.

| File | Responsibility |
|---|---|
| [native/align.cpp](../native/align.cpp) | Role connections, correlated OKVS, branch scheduling and final output |
| [native/primitives.h](../native/primitives.h) | OKVS wrapper, literal bOPPRF, bssPMT and programming workers |
| [alignbench/datasets.py](../alignbench/datasets.py) | Seeded synthetic datasets and the independent set oracle |
| [alignbench/run.py](../alignbench/run.py) | Native process lifecycle, logs, fingerprints and output checks |
| [alignbench/ablation.py](../alignbench/ablation.py) | Matched inputs, randomized profile order and measured summaries |
| [tests/test_native.py](../tests/test_native.py) | Native boundaries and small programming chunks in every profile |
| [scripts/reader_check.py](../scripts/reader_check.py) | Four small runs with explicit expected result sizes |
| [scripts/verify_evidence.py](../scripts/verify_evidence.py) | Recompute recorded outputs and audit fingerprints and traffic |

## Protocol map

The primary specification is the supplied English `main.tex`. This table
keeps its steps separate from implementation choices.

| Manuscript step | Code location | Scheduling change |
|---|---|---|
| P1 samples labels and constructs D1 | `main`, correlated OKVS block | Same operation in every profile |
| P1 creates D2 and seed shares | `main`, ordinary-party setup | PRG seeds stay fresh per execution |
| P2 through P(m-1) refresh locally | `Okvs::refresh` and P2 aggregation | Contributor roles already run independently |
| P1/P2 label membership | `bopprf`, label domain | May overlap the last-party branch |
| Membership in Xm | `lastPredicate`, intersection branch | Same RsOPPRF predicate |
| Nonmembership in Xm | `lastPredicate`, bssPMT and ROT | Prepared ROT uses a masked choice correction |
| Output recovery | `main`, secure reconstruction block | Existing GMW refinement; unchanged by these optimizations |

The manuscript lists direct reconstruction from sender shares. The artifact
uses a secure zero test instead, because direct delivery exposes the two
intermediate predicates. [Protocol review](PROTOCOL_REVIEW.md) explains this
existing change and the remaining proof obligation. It should not be mistaken
for a scheduling optimization or a verbatim implementation of that step.

## Trace one execution

P1 connects to the other roles, samples its labels and distributes correlated
shares. P3 through P(m-1) refresh their vectors and send them to P2. P2 adds
those vectors to its own refresh and obtains the sender label set. P1 and P2
then run the label bOPPRF.

`lastPredicate` handles the other condition. P1 is the receiver and Pm is the
sender. It uses bOPPRF for intersection, or bssPMT and ROT for difference.
The parallel profiles launch this function in a separate task before the
correlated-OKVS block. Its PRNG, counters and socket are separate from those
used by the label branch.

After both predicates are ready, Pm sends its residual to P2. P1 and P2 run
the secure zero circuit; only P1 reconstructs its output bits. A completion
barrier keeps final waiting and traffic in the execution interval.

## Where to inspect a run

`config.json` records the inputs' fingerprints, native source and binary
fingerprints, profile and public sizes. `P1.log` through `Pm.log` belong to
individual processes. `Pi.json` contains that role's timing and byte counters.
`output.txt` contains P1's identifiers, and `result.json` compares them with
the independent oracle. A failed process leaves `failure.json` and log tails.

Phase intervals can overlap in the parallel profiles. Adding their durations
would count concurrent work twice. Compare `core_seconds` and inspect the
phase intervals to explain where time was spent.
