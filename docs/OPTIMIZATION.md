# What the optimization profiles do

The profiles share the same input sets, native primitives and output test.
For intersection, `precomputed` follows the same path as `parallel`; the
prepared ROT path is used only for difference queries.
`baseline` is retained so each change can be measured in the same build.

## Independent predicates

The last-party predicate uses X1 and Xm. It does not need P2's reduced label
set, so it can start while the ordinary parties prepare and refresh OKVS.
`parallel` runs that path in a separate task. The two paths meet before the
secure output circuit. Separate sockets and fresh PRNG seeds keep their
protocol messages and random state apart.

## Fresh ROT before membership bits

In the difference query, the original ROT receiver choice is the private
bssPMT share e1. It is unavailable until membership testing finishes. The
`precomputed` profile instead samples a private random choice c, runs ROT
on a separate channel while bssPMT runs, and later sends d = c XOR e1.
The sender selects r[e0 XOR d]; the receiver already holds r[c].

The selected indices agree exactly when e0 XOR e1 is zero. For either fixed
e1, a fresh uniform c makes d uniform. The correction therefore preserves
the nonmembership construction without revealing e1. The ROT values are
consumed once. Their generation, base OTs, communication and correction all
remain in the full-execution accounting.

## Programming and connections

`optimized` also partitions large programming lists into disjoint row ranges.
Masks are sampled on the caller thread before workers start. Workers only
read those masks and the sender keys; they never share a mutable PRNG.
Lists smaller than 4096 entries stay on one thread to avoid worker overhead.

The optimized topology opens the required P1 and P2 edges, rather than every
pair of parties: 2m-3 edges instead of m(m-1)/2. Prepared ROT adds one
P1/Pm connection in difference mode. Socket counters include its traffic.
Connection setup remains outside `core_seconds` and inside total/wall time.

## Boundaries

The current literal backend still does O(n1*(n2+nm)) programming work.
Parallel workers do not change that bound. Correlated OKVS is still refreshed
for each execution, and no base-OT cache is reused across runs. This avoids
silently making persistent-state assumptions that the current artifact has
not justified.

The output still goes only to P1. The existing secure reconstruction
refinement remains in every profile; see [protocol review](PROTOCOL_REVIEW.md).
The optimization comparisons are implementation ablations, not a new proof
of the manuscript's end-to-end security claim.

## Compare the profiles

`alignbench.ablation` shuffles the order of parameter blocks and profiles
with a public fixed seed. Within each block all profiles receive identical
input files, while cryptographic randomness remains fresh. The summary
contains means, sample standard deviations, medians, traffic, memory and
paired speedup estimates. Five repetitions are a small controlled study;
read the raw measurements and uncertainty before making a performance claim.
