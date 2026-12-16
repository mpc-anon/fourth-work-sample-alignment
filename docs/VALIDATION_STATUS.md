# Current validation status

The four-profile optimization revision is awaiting native Docker validation.
The 110 records below belong to the previously verified revision. They are
retained as historical evidence and are not measurements of the new profiles.

# Previous verified revision

The Docker image built successfully on a GitHub-hosted Ubuntu Linux runner. All eight unittest methods passed without skips. Native integration tests executed 54 boundary cases and two chunking cases; the repeated pilot suite executed 54 additional cases. Parties were separate native C++ processes using real OKVS, OPPRF, GMW and ROT implementations.

All 110 executions returned the exact expected identifier sets. Independent post-download verification checked dataset/output fingerprints, duplicates, actual set operations, role counts, aggregate byte conservation and recorded core timing arithmetic. The downloaded archive digest matches GitHub's artifact digest. Delivered native source hashes match the measured native source.

See RESULTS.md and ../evidence/provenance.json for the successful run URL, source commit, binary fingerprint and summary. Full inputs, logs and metrics are retained under ../evidence/native-20261216.

The empty-first-party tests exposed a zero-length socket operation stall in the initial implementation. Both sender and receiver now skip block transport when the publicly known vector length is zero. The fixed code passed all empty-input cases. The CI job condition was also changed from always() to !cancelled(), and native regression runtime is bounded.

These checks establish the tested output behavior and Docker build, not a privacy theorem or production audit. Large-scale efficient batching, matched baseline experiments, LAN/WAN measurements and a complete simulation proof of the reconstruction refinement remain outside the verified evidence. The CPU model was not recorded.
