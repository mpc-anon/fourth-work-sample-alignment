# Experiment design

Run correctness before timing. Native integration checks cover m=3,4,5, both queries and nine overlap/empty/unequal configurations, plus small chunk limits. A separate Python oracle runs only after native roles exit and verifies exact output, duplicate freedom and byte conservation.

The timing default is m in {3,4,5}, size in {16,64,256}, both modes and three independently randomized executions per configuration. Public dataset seeds control synthetic identifiers only. OS entropy seeds every cryptographic role. Record mean, sample standard deviation and median. Three repetitions provide pilot measurements, not strong publication confidence; expand repetitions and report hardware before drawing performance conclusions.

`core_seconds` is the slowest role's interval after channel setup, including public setup, correlated preprocessing, OT setup, all online work and completion barriers. `wall_seconds` additionally includes process launch. Phase intervals are local elapsed times and may include waits, so phases from different roles must not be summed into a claimed wall time. Peak RSS is per-role maximum, not total concurrent memory. `sent_bytes` is summed application-level transmitted bytes and is checked against aggregate received bytes.

No reference-project execution is relabeled as a fourth-work result. Native evidence is currently pending because the authoring environment cannot access Docker's named pipe. CI can build the fixed Docker context and run the native regression tests when uploaded. LAN/WAN shaping, large datasets, optimized linear batching, baseline implementations and the revised protocol's full proof remain future work.
