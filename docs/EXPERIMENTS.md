# Experiment entry points

Use [SETUP.md](SETUP.md) for commands and [RESULTS.md](RESULTS.md) for the
published measurements. These entry points serve different purposes:

| Entry point | What it runs |
|---|---|
| `scripts/reader_check.py` | Four tiny acceptance runs with expected outputs |
| `python -m unittest discover -s tests -v` | Unit methods and 296 native boundary/chunking runs |
| `python -m alignbench.run` | One configurable native execution |
| `python -m alignbench.suite` | Repeated runs of one selected profile |
| `python -m alignbench.ablation` | Four profiles on matched inputs in randomized order |
| `scripts/verify_evidence.py` | Read-only audit of saved execution records |

The optimization study uses m in {3,5,8}, n in {64,256,1024}, both queries,
four profiles and five repetitions: 360 timed executions. Each matched block
uses the same input fingerprints in all profiles. Dataset seeds are public;
cryptographic coins come from fresh OS entropy.

The native boundary tests cover m in {3,4,5,8}, all nine configured dataset
cases and both queries in every profile. Small chunk limits add eight runs.
CI retains these records through ALIGN_TEST_RECORDS rather than deleting the
temporary directories at the end of the tests.

## Read the counters

`core_seconds` is the slowest role's duration after channel setup. It includes
fresh OKVS work, primitive/base-OT setup, all predicate work, reconstruction
and completion barriers. `wall_seconds` also includes process launch and
channel setup. Phase intervals are local elapsed times, may include waiting,
and may overlap. Adding them across roles or branches overcounts work.

`sent_bytes` sums application-level transmitted bytes once. The runner checks
that this equals all roles' received bytes. TCP/IP headers are outside this
counter. Peak RSS is the largest per-role maximum, not total concurrent RAM.
The configuration records the source/binary fingerprints, CPU model and
available CPUs, listener interval and system ephemeral ports.

The current transport is unshaped loopback TCP. The profiles do not establish
WAN performance, malicious security, a linear programming backend or matched
external-baseline speedups. Those would require separate implementations or
experiments rather than extrapolation from this collection.
