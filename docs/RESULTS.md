# Optimization results

The [verified Docker run](https://github.com/mpc-anon/fourth-work-sample-alignment/actions/runs/49826001660) completed the reader example, all native boundary tests and the four-profile comparison. Independent verification of the downloaded archive found **660 exact outputs and balanced traffic in every run**. The archive digest matches GitHub's recorded digest.

| Part of the check | Native executions |
|---|---:|
| Reader quick check | 4 |
| Boundaries and chunking | 296 |
| Matched-input timing study | 360 |
| Total | 660 |

## What changed in elapsed time

The timing study uses three party counts (3, 5, 8), three sizes per party (64, 256, 1024), both queries and five repetitions. Profile order is randomized within matched-input blocks. Each run starts fresh native processes and fresh cryptographic state.

| Profile | Geometric mean of paired speedups | Median paired speedup |
|---|---:|---:|
| parallel | 1.256x | 1.183x |
| precomputed | 1.264x | 1.189x |
| optimized | 1.370x | 1.224x |

A speedup is baseline core time divided by profile core time. These aggregate values cover the 90 matched blocks in this grid, not every possible workload. Some small cases were slower. For intersection, the parallel and precomputed profiles run the same path; their timing difference is measurement variation.

The host reports **AMD EPYC 9V45 96-Core Processor**, with **4 logical CPUs available**. Every primitive requests two workers. Parallel branches can have several primitives active at once, so the study measures scheduling on this host rather than a fixed global thread budget.

## Baseline and optimized by case

Times are mean core seconds across five repetitions. The paired speedup uses the geometric mean of the five matched ratios. Sample SDs, bootstrap intervals, memory and communication are in the linked full summary.

| Parties | Size/party | Query | Baseline (s) | Optimized (s) | Paired speedup |
|---|---:|---|---:|---:|---:|
| 3 | 64 | intersection | 0.03482 | 0.02849 | 1.223x |
| 3 | 64 | difference | 0.05608 | 0.04814 | 1.166x |
| 3 | 256 | intersection | 0.06471 | 0.05081 | 1.274x |
| 3 | 256 | difference | 0.09493 | 0.07817 | 1.214x |
| 3 | 1024 | intersection | 0.67546 | 0.33969 | 1.988x |
| 3 | 1024 | difference | 0.73224 | 0.38867 | 1.884x |
| 5 | 64 | intersection | 0.03650 | 0.03262 | 1.119x |
| 5 | 64 | difference | 0.05710 | 0.05252 | 1.087x |
| 5 | 256 | intersection | 0.06733 | 0.05459 | 1.236x |
| 5 | 256 | difference | 0.09414 | 0.07759 | 1.213x |
| 5 | 1024 | intersection | 0.68147 | 0.34979 | 1.948x |
| 5 | 1024 | difference | 0.72249 | 0.39135 | 1.846x |
| 8 | 64 | intersection | 0.03754 | 0.03592 | 1.046x |
| 8 | 64 | difference | 0.05948 | 0.05596 | 1.065x |
| 8 | 256 | intersection | 0.07041 | 0.05945 | 1.186x |
| 8 | 256 | difference | 0.09447 | 0.08483 | 1.115x |
| 8 | 1024 | intersection | 0.69956 | 0.35390 | 1.975x |
| 8 | 1024 | difference | 0.73608 | 0.39966 | 1.842x |

Core time includes fresh primitive setup, correlated OKVS work, all predicate computation, ROT preparation/correction, reconstruction and completion barriers. Connection setup is reported separately and is included in wall time. Phase intervals overlap and must not be added together. The transport is unshaped localhost TCP.

The literal programming backend still has quadratic work in the sender/candidate product. These measurements do not establish the manuscript's assumed linear batching bound, LAN/WAN performance or a matched comparison with another library.

## Inspect the records

- [Full timing summary (CSV)](../evidence/optimization-20261216/optimization/summary.csv)
- [Full timing summary (JSON)](../evidence/optimization-20261216/optimization/summary.json)
- [Randomized run order](../evidence/optimization-20261216/optimization/run-order.json)
- [Reader acceptance verdict](../evidence/optimization-20261216/reader-quick/complete.json)
- [Native test log](../evidence/optimization-20261216/native-tests.log)
- [Independent record verification](../evidence/optimization-verification.json)
- [Source, binary and archive provenance](../evidence/optimization-provenance.json)

Run the stored-record check after building the image:

```powershell
docker run --rm --mount "type=bind,source=$($PWD.Path)/evidence,target=/evidence,readonly" fourth-align:research scripts/verify_evidence.py /evidence/optimization-20261216 --expected-runs 660
```

The earlier 110-run pilot is retained in `evidence/native-20261216` with its own provenance. It belongs to the preceding revision and is not included in the optimization ratios above.
