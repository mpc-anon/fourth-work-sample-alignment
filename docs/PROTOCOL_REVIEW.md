# Protocol review and concrete profile

## Raw-share leakage

In the manuscript P1 knows uT and uX. P2 sends rT, while Pm sends rX. P1 can test uT+rT=0 and uX+rX=0 separately, although the ideal functionality reveals only their conjunction. For a candidate excluded by the final query, these tests can distinguish two honest-input worlds with identical ideal output. This applies to both query modes. It is a privacy defect, not an output correctness defect.

A mask shared only by P2 and Pm would address an isolated P1 but would not establish the manuscript's corruption condition: P1 and Pm may collude. Therefore this artifact does not use that masking-only repair.

## Secure reconstruction refinement

Pm sends its local final-predicate residual to P2 over their assumed private channel. P1 holds a=uT+uX; P2 holds b=rT+rX. They execute a genuine two-party GMW isZero circuit on additive shares a,b. P2 sends only its GMW output bit share to P1. P1 reconstructs the predicate bit and recovers identifiers in its own candidate order. P1 never receives either raw sender mask from this reconstruction.

The manuscript's permitted corruption sets never contain both P1 and P2. Thus the reconstruction boundary has at least one honest GMW participant. This explains the repair's intended boundary; it is not a substitute for a full joint-view simulation proof of the multi-party protocol, including the correlated OKVS stage, observable aborts and underlying primitives.

## Concrete primitives

The wrapper uses Baxos with a fresh independent GF128 column and uniform-fiber refresh, derived from reference 5ccb2ea. All ordinary parties share the same OKVS public map, vector length and maximum ordinary-party capacity. Pm is excluded from that reduction. With m=3 there are no seed parties; D2=D1, followed by P2's randomized refresh.

The implementation uses real RsOPPRF programming, GMW membership bits and IKNP random OT; no ideal functionality is used in a native process. OPPRF keys contain a domain and candidate index. Nonmatching OPPRF values and accidental cancellation of two false residuals have nonzero correctness error. Field size is 128 bits; component statistical parameters are 40 bits. These numbers do not assert a 128-bit whole-execution correctness bound. A total bound must include solver, base rank, padding, label collisions, false-pair matches and all primitive errors.

Each batch presently programs every sender key for each candidate. This is deliberately explicit: n1*max(1,n2) entries in the label test and n1*max(1,nm) in the final-party test. Difference adds GMW membership plus ROT. Final reconstruction adds GMW in both modes. Chunking bounds programming memory only. The manuscript's O(m*n*lambda) claim assumes a different efficient batched instantiation and cannot be inferred from these runs.

## Output and specification discrepancies

The introduction mentions output to all parties, but the abstract, protocol and ideal functionality designate only P1. This implementation follows the latter. T'_k and X_m,k are not given a concrete binning algorithm in the manuscript; the literal profile uses the complete corresponding sender set for each candidate. Empty sender sets use a distinct dummy namespace. Empty candidate sets execute no OT/GMW instances and return an empty output.

## Transport and threat-model limits

All roles use loopback TCP with deterministic port allocation. The baseline, parallel and precomputed profiles retain the full party mesh; the optimized profile opens only required P1/P2 edges. Prepared ROT has a separate P1/Pm connection. Inputs are generated centrally for benchmarking and remain accessible to the harness. Each native role reads only its own input file, but the same-user OS does not enforce isolation. Public sizes, query mode, party count and parameters are leaked. Deployment requires confidential authenticated channels. No malicious security or audited collusion-security claim is made.
