# Large-sender audit across party counts

This workload uses 3, 5 or 10 parties. P1 holds eight candidates, and every other party holds 65,536, 262,144 or 1,048,576 identifiers. Both queries run under both profiles on three matched input seeds per setting. The data are synthetic. They model a shortlist audit rather than a balanced alignment of equally large inputs.

Run the [Large-sender scaling workflow](https://github.com/mpc-anon/fourth-work-sample-alignment/actions/workflows/large-sender-scaling.yml) to reproduce the test. The [recorded run](https://github.com/mpc-anon/fourth-work-sample-alignment/actions/runs/49973574431) contains runner logs and the initial archives. The archived records below preserve the exact native outputs, configuration and role counters.

## Largest sender size

Each sender holds 1,048,576 identifiers. Values are mean core seconds across three runs.

| Parties | Query | Sequential | Optimized |
|--:|:--|--:|--:|
| 3 | Intersection | 10.303 | 7.689 |
| 3 | Difference | 10.655 | 7.948 |
| 5 | Intersection | 10.623 | 8.208 |
| 5 | Difference | 11.034 | 8.522 |
| 10 | Intersection | 12.251 | 11.284 |
| 10 | Difference | 12.657 | 11.469 |

The paired geometric mean core speedup is 1.149× across 54 blocks. The jobs for the two query types use separate runners. Compare party counts, sizes and profiles within each query.

- [Aggregate timing and traffic](../evidence/large-sender-scaling/summary.csv)
- [Paired timing ratios](../evidence/large-sender-scaling/pairs.csv)
- [Independent verification and host records](../evidence/large-sender-scaling/verification.json)
- [Intersection archive](../evidence/large-sender-scaling/large-sender-scaling-intersection.zip)
- [Difference archive](../evidence/large-sender-scaling/large-sender-scaling-difference.zip)
