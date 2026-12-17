# Unbalanced large-sender pilot

This pilot evaluates both queries with three parties. P1 holds eight candidates. P2 and P3 each hold 65,536, 262,144 or 1,048,576 identifiers. It runs the native Optimized profile with two workers per primitive and three seeds per size and query.

| Query | P2 and P3 size each | Mean core time (s) | Mean wall time (s) | Mean sent payload (MB) |
|:--|--:|--:|--:|--:|
| Intersection | 65,536 | 0.306 | 0.377 | 25.41 |
| Intersection | 262,144 | 1.375 | 1.685 | 101.47 |
| Intersection | 1,048,576 | 5.959 | 7.742 | 392.15 |
| Difference | 65,536 | 0.348 | 0.424 | 25.50 |
| Difference | 262,144 | 1.549 | 1.920 | 101.55 |
| Difference | 1,048,576 | 6.263 | 8.226 | 392.23 |

The two query jobs ran on different hosts. Compare sizes within each query. Core time includes fresh cryptographic setup and excludes connection setup. Wall time includes connection setup. The sender-size pilot uses a fixed candidate count and therefore exercises a different scaling regime from the balanced benchmark.

To reproduce, run the [Unbalanced large-sender pilot](https://github.com/mpc-anon/fourth-work-sample-alignment/actions/workflows/large-unbalanced.yml) from GitHub Actions. The [recorded pilot run](https://github.com/mpc-anon/fourth-work-sample-alignment/actions/runs/49968086402) contains the job logs and downloadable artifacts. The archive copies and local check are retained here:

- [Summary CSV](../evidence/unbalanced-20261217/summary.csv)
- [Verification and archive hashes](../evidence/unbalanced-20261217/verification.json)
- [Raw intersection archive](../evidence/unbalanced-20261217/unbalanced-intersection.zip)
- [Raw difference archive](../evidence/unbalanced-20261217/unbalanced-difference.zip)

The verifier regenerated all party inputs, checked the recorded input hashes, computed exact reference outputs, compared the native output files, and reconciled every run's role-level traffic totals. All 18 native outputs contained the two expected identifiers.
