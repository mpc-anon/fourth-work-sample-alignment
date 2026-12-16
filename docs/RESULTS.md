# Recorded native execution results

Verified source commit: `a3fe620c1dd12e64e40a4338dbf68490ab116aa3`.

[Successful Docker/CI execution](https://github.com/mpc-anon/fourth-work-sample-alignment/actions/runs/49738763929) produced 110 native protocol executions: 56 boundary/chunking runs and 54 pilot timing runs. Independent verification checked exact output sets, duplicate freedom, input/output SHA256 fingerprints and aggregate socket-byte conservation for all 110 records. All checks passed. The eight unittest methods passed without skips.

Pilot timings use three independently randomized executions per configuration, with 3, 4 or 5 colocated parties and 16, 64 or 256 identifiers per party. All roles request two threads. These are small-scale measurements of the literal batching profile; they do not establish the manuscript's linear complexity or a speedup over named baselines.

| Parties | Identifiers/party | Query | Mean core time (s) | Sample SD (s) | Mean sent MiB |
|---|---|---|---|---|---|
| 3 | 16 | intersection | 0.031665 | 0.001281 | 0.667 |
| 3 | 16 | difference | 0.055319 | 0.002644 | 0.746 |
| 3 | 64 | intersection | 0.034245 | 0.000278 | 0.823 |
| 3 | 64 | difference | 0.054895 | 0.001078 | 0.902 |
| 3 | 256 | intersection | 0.062948 | 0.001426 | 3.383 |
| 3 | 256 | difference | 0.089812 | 0.001542 | 3.477 |
| 4 | 16 | intersection | 0.032174 | 0.000924 | 0.668 |
| 4 | 16 | difference | 0.053447 | 0.000998 | 0.747 |
| 4 | 64 | intersection | 0.033725 | 0.000693 | 0.826 |
| 4 | 64 | difference | 0.057522 | 0.001409 | 0.905 |
| 4 | 256 | intersection | 0.066686 | 0.001758 | 3.390 |
| 4 | 256 | difference | 0.094692 | 0.000747 | 3.484 |
| 5 | 16 | intersection | 0.034525 | 0.001321 | 0.669 |
| 5 | 16 | difference | 0.068608 | 0.018218 | 0.748 |
| 5 | 64 | intersection | 0.034836 | 0.000661 | 0.828 |
| 5 | 64 | difference | 0.057066 | 0.001820 | 0.907 |
| 5 | 256 | intersection | 0.067786 | 0.001048 | 3.397 |
| 5 | 256 | difference | 0.091728 | 0.002779 | 3.490 |

Core time is the maximum role duration after channel setup, including correlated preprocessing, base OTs, predicate evaluation, secure reconstruction and completion barriers. It is not a pure online-only measurement. The runner uses a GitHub-hosted Ubuntu Linux environment and unshaped loopback TCP. The CPU model was not recorded, so the measurements should not be used for matched-hardware comparisons.

Native binary SHA256: `d43a5656af8cff3063e1a716e987621a194c6e8ad86a4bb28f306a7d26c89ecb`.

Downloaded artifact digest: `sha256:a2be4f13578a521a876da31e548dcfda7e26700d0783155eaee2fd2342fbadd8`.

The source archives, full synthetic inputs, role logs, raw per-run records, summaries and independent verification output are retained under `evidence/`. Recheck them with:

```sh
python scripts/verify_evidence.py evidence/native-20261216 --expected-runs 110
```
