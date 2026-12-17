# Validation status

The current native code passed its Docker build, the reader acceptance check,
all 11 unittest methods without skips, and the four-profile timing study.
The published collection contains 660 successful native executions: four
reader checks, 296 boundary/chunking cases and 360 timing runs. All recorded
sets were exact, and sent/received application bytes balanced in each run.

The downloaded archive passed an independent check of inputs, outputs,
duplicates, fingerprints, role counts and traffic arithmetic. Its digest
matches the GitHub artifact digest. The current native sources match the
sources recorded by these runs. See [results](RESULTS.md) for the run link,
source commit, hardware and binary fingerprint.

The tests cover 3, 4, 5 and 8 parties in boundary cases. The timing study uses
3, 5 and 8 parties, sizes 64, 256 and 1024 per party, both queries and five
repetitions per profile. The reader check exercises the documented small
Docker path. The PowerShell helper has also been parsed locally; its Docker
commands are the same commands exercised by CI.

A preceding run exposed listener/client port collisions. The runner now reads
the system ephemeral-port range, chooses listeners outside it and records
the interval in config.json. Empty block vectors also skip transport on both
sides. The current suite passed these cases.

Output correctness does not prove privacy. The secure reconstruction
refinement, encoding/rank assumptions and transport limits are described in
[protocol review](PROTOCOL_REVIEW.md). Large-scale linear batching,
authenticated multi-host transport, LAN/WAN measurements and matched external
baselines remain outside this verified collection. The earlier 110-run pilot
is kept separately as historical evidence.
