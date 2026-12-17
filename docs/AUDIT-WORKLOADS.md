# Audit workload ablations and shortlist sensitivity

These experiments add two measured studies to the [large-sender scaling grid](LARGE-SENDER-SCALING.md). The native implementation and Docker environment are the same. All inputs are synthetic. Each query returns two expected identifiers.

| Study | Parties | Identifiers per sender | Recipient shortlist | Execution profiles | Native runs |
|--|--|--|--|--|--:|
| Profile changes | 3, 10 | 262,144 | 8 | Sequential, Parallel, Precomputed, Optimized | 80 |
| Shortlist size | 3, 10 | 65,536 | 8, 32, 128 | Sequential, Optimized | 120 |

The jobs are split by study and query. Within a job, profiles use identical inputs in five matched blocks per configuration, with randomized profile order. Wall time includes connection setup. The archives hold the per-run host, native source fingerprints, process times, payload counters and returned identifiers.

## Adjacent profile ratios

Each value is the geometric mean of five paired wall-time ratios. A ratio above one favors the changed profile. Intersection does not use ROT, so its preparation comparison exercises the same code path. At this sender size, there is one candidate row per chunk, which disables row splitting in the sparse-link comparison.

| Parties | Query | Branch overlap | Prepared ROT | Sparse links |
|--:|--|--:|--:|--:|
| 3 | Intersection | 1.337 | 1.017 | 0.968 |
| 3 | Difference | 1.328 | 1.001 | 1.014 |
| 10 | Intersection | 0.989 | 0.976 | 1.160 |
| 10 | Difference | 1.067 | 0.993 | 0.912 |

## Reproduction and evidence

Run the [audit experiment workflow](https://github.com/mpc-anon/fourth-work-sample-alignment/actions/workflows/audit-experiments.yml) to repeat the study. The [recorded workflow run](https://github.com/mpc-anon/fourth-work-sample-alignment/actions/runs/50009776968) contains the execution logs. Independent verification regenerated the input hashes and exact reference outputs and checked all 200 native records.

- [Aggregate measurements](../evidence/audit-workloads/audit-results.csv)
- [Adjacent profile pairs](../evidence/audit-workloads/audit-profile-pairs.csv)
- [Verification and archive hashes](../evidence/audit-workloads/audit-summary.json)
- [Archive index](../evidence/audit-workloads/audit-artifact-index.json)
- [audit-candidates-difference](../evidence/audit-workloads/audit-candidates-difference.zip)
- [audit-profiles-difference](../evidence/audit-workloads/audit-profiles-difference.zip)
- [audit-profiles-intersection](../evidence/audit-workloads/audit-profiles-intersection.zip)
- [audit-candidates-intersection](../evidence/audit-workloads/audit-candidates-intersection.zip)
