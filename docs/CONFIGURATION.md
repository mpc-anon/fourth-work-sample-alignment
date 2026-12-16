# Configuration

For a single execution, run `python -m alignbench.run` inside the image.

| Option | Meaning | Default |
|---|---|---|
| `--output` | New record directory | Required |
| `--profile` | baseline, parallel, precomputed or optimized | optimized |
| `--parties` | Number of roles, from 3 to 32 | 4 |
| `--size` | Nominal identifiers per role | 64 |
| `--mode` | intersection or difference | intersection |
| `--case` | Synthetic overlap pattern | partial |
| `--seed` | Public dataset seed | 1 |
| `--threads` | Workers requested by each primitive | 2 |
| `--cap` | Target programming entries per chunk | 262144 |
| `--timeout` | Whole-case timeout in seconds | 600 |

`partial` gives the ordinary parties a shared half of their identifiers.
The last party contains half of that common region. For size 8, both queries
therefore return two identifiers. Other cases are `identical`, `disjoint`,
`empty_first`, `empty_pivot`, `empty_last`, `unequal`, `all_empty` and
`no_common_prefix`. Their actual per-party sizes are recorded in the config.

The dataset seed does not seed cryptographic randomness. Each role starts
from OS entropy. PRNG seeds and ROT material are fresh for each execution.
The field is GF(2^128); the current Baxos and RsOPPRF statistical settings
are 40 bits. These component settings are not a whole-protocol failure bound.

The chunk target bounds a programming batch, except that at least one full
sender row must fit. Reducing it can increase the number of OPPRF invocations;
it does not reduce total programming work. Each task owns its PRNG. Enabling
parallel branches can use more concurrent workers than the per-primitive
`--threads` value.

All roles run in one container. Each reads its own file, but this benchmark
does not enforce OS-level isolation between roles. The local TCP transport
is unauthenticated. Public sizes and profile choices are known to all roles.
