# The four-party reader example

Run `scripts/reader_check.py` as described in [SETUP.md](../../docs/SETUP.md).
It uses the `partial` generator with four parties, size 8 and dataset seed 1.
The names below explain the generated identifiers; native inputs contain
only their 128-bit hexadecimal hashes.

| Set | Contents |
|---|---|
| X1 | common/0 through common/3; four private/0 identifiers |
| X2 | common/0 through common/3; four private/1 identifiers |
| X3 | common/0 through common/3; four private/2 identifiers |
| X4 | common/0 and common/1; six private/3 identifiers |

| Query | Expected labels | Expected native identifiers |
|---|---|---|
| Intersection | common/0, common/1 | `aaefd7ce0a73bcfab89827eecea237df`, `58a363e58c2a487f0e4ce3cb19975ded` |
| Difference | common/2, common/3 | `d17a7eb3bdab835d80e88530456934fd`, `995cfc3fccc422dc1b53d65ac11e6d4c` |

P1 alone opens these results. The runner checks them independently after the
native parties exit. Both baseline and optimized profiles must return the
same two sets. Timing for this tiny example is an acceptance check, not a
large-input benchmark.
