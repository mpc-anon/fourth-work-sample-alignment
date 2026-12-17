# Run Work4 with Docker

The tested target is Linux on x86-64. On Windows, Docker Desktop must be
running Linux containers. Builds on other architectures have not been
validated. The container contains the C++ toolchain, native dependencies and
Python runner, so a reader does not need to install those on the host.

## Check the engine

Run these in your own terminal:

```text
docker version
docker info
```

Both commands must reach the server. On Windows, a client version followed by
`Access is denied` means that terminal cannot connect to the engine. Check
the account running the terminal and Docker Desktop's access configuration
before trying a build. A Windows-container engine will not build this image.

The first build needs network access to the pinned GHCR base image. The
volePSI and sparsehash source archives are already in `vendor/`. Keep enough
free disk space for the base image, compiler files and Docker's build cache.
A cold build takes longer than a run of the small example.

## Clone and build

```text
git clone https://github.com/mpc-anon/fourth-work-sample-alignment.git
cd fourth-work-sample-alignment
docker build -t fourth-align:research .
```

Build from the repository root. The build ends by linking `align_native`.
The image entry point is Python, and `ALIGN_BINARY` points to that native
executable inside the image.

## Quick acceptance check

Windows PowerShell:

```powershell
New-Item -ItemType Directory -Force results | Out-Null
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" fourth-align:research scripts/reader_check.py --output /results/quick-001
Get-Content results/quick-001/complete.json
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" fourth-align:research scripts/verify_evidence.py /results/quick-001 --expected-runs 4
```

Linux or a POSIX shell:

```sh
mkdir -p results
docker run --rm -v "$PWD/results:/results" fourth-align:research scripts/reader_check.py --output /results/quick-001
cat results/quick-001/complete.json
docker run --rm -v "$PWD/results:/results" fourth-align:research scripts/verify_evidence.py /results/quick-001 --expected-runs 4
```

Expect four successful native executions: two profiles times two queries.
Each output contains exactly two identifiers. `complete.json` must contain
`passed: true`; the verifier must report four exact outputs and balanced
traffic. The [readable example](../examples/readable-demo/README.md) lists the
identifiers behind this test.

Each output directory is created once. For another attempt, use a new name
such as `quick-002`; a run refuses to overwrite earlier records.

## One query at a time

```powershell
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" fourth-align:research -m alignbench.run --profile optimized --parties 4 --size 64 --mode intersection --output /results/intersection-001
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" fourth-align:research -m alignbench.run --profile optimized --parties 4 --size 64 --mode difference --output /results/difference-001
```

Read `result.json`, `config.json`, `output.txt` and the role logs in the host
output directory. No host port mapping is needed: the benchmark processes
communicate over loopback inside one container.

## Tests and optimization experiments

The Windows helper keeps a transcript and chooses a fresh output name:

```powershell
powershell -File scripts/reproduce.ps1 -Stage Quick
powershell -File scripts/reproduce.ps1 -Stage Tests -SkipBuild
powershell -File scripts/reproduce.ps1 -Stage Ablation -SkipBuild
```

`Quick` runs four tiny cases. `Tests` runs the unit methods, including 296
native boundary/chunking executions across all four profiles. `Ablation`
runs 360 matched-input measurements: three party counts, three sizes, two
queries, four profiles and five repetitions. `All` runs all three stages.

The equivalent Linux test command is:

```sh
docker run --rm -v "$PWD/results:/results" -e ALIGN_TEST_RECORDS=/results/tests-001/correctness fourth-align:research -m unittest discover -s tests -v
docker run --rm -v "$PWD/results:/results" fourth-align:research -m alignbench.ablation --output /results/ablation-001 --parties 3 5 8 --sizes 64 256 1024 --repetitions 5
docker run --rm -v "$PWD/results:/results" fourth-align:research scripts/verify_evidence.py /results/ablation-001 --expected-runs 360
```

Native tests should not be skipped inside the image. Running Python tests on
a host without the C++ binary skips those integration methods and is not a
substitute for the Docker check.

## What the helper leaves on disk

For a quick run, the generated directory looks like this:

```text
results/reader-DATE-ID/
  quick/
    complete.json
    baseline-intersection/
    baseline-difference/
    optimized-intersection/
    optimized-difference/
  verification.json
```

If your PowerShell execution policy blocks `.ps1` files, use the manual Docker
commands above. Those commands do not require changing a system policy.
The image and experiment code are the same in both paths.
