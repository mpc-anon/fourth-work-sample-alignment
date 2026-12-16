"""Matched-input randomized-order ablation of real native execution profiles."""

import argparse, csv, json, math, random, statistics
from pathlib import Path
from .run import run_case

PROFILES = ("baseline", "parallel", "precomputed", "optimized")


def bootstrap_ratio(base, variant):
    logs = [math.log(a / b) for a, b in zip(base, variant)]
    rng = random.Random(20261216)
    samples = []
    for _ in range(5000):
        samples.append(math.exp(statistics.mean(rng.choices(logs, k=len(logs)))))
    samples.sort()
    return (
        math.exp(statistics.mean(logs)),
        samples[int(0.025 * len(samples))],
        samples[int(0.975 * len(samples))],
    )


def summarize(records):
    groups = {}
    for r in records:
        c = r["config"]
        key = (c["parties"], c["nominal_size"], c["mode"], c["profile"])
        groups.setdefault(key, []).append(r)
    rows = []
    for (m, n, mode, profile), runs in sorted(groups.items()):
        runs = sorted(runs, key=lambda r: r["config"]["seed"])
        times = [r["core_seconds"] for r in runs]
        row = dict(
            parties=m,
            size=n,
            mode=mode,
            profile=profile,
            repetitions=len(runs),
            mean_seconds=statistics.mean(times),
            sd_seconds=statistics.stdev(times) if len(times) > 1 else None,
            median_seconds=statistics.median(times),
            mean_wall_seconds=statistics.mean(r["wall_seconds"] for r in runs),
            mean_sent_bytes=statistics.mean(r["sent_bytes"] for r in runs),
            max_rss_kib=max(r["max_role_rss_kib"] for r in runs),
            connections=sum(x["connection_count"] for x in runs[0]["roles"]) // 2,
        )
        baseline = groups.get((m, n, mode, "baseline"), [])
        if len(baseline) == len(runs):
            baseline = sorted(baseline, key=lambda r: r["config"]["seed"])
            assert [r["config"]["seed"] for r in runs] == [r["config"]["seed"] for r in baseline]
            assert all(
                a["config"]["input_sha256"] == b["config"]["input_sha256"]
                for a, b in zip(runs, baseline)
            )
            speed, low, high = bootstrap_ratio([r["core_seconds"] for r in baseline], times)
            row.update(
                paired_geomean_speedup=speed,
                paired_bootstrap_95_low=low,
                paired_bootstrap_95_high=high,
            )
        rows.append(row)
    return rows


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--output", required=True)
    p.add_argument("--parties", nargs="+", type=int, default=[3, 5, 8])
    p.add_argument("--sizes", nargs="+", type=int, default=[64, 256, 1024])
    p.add_argument("--repetitions", type=int, default=5)
    p.add_argument("--threads", type=int, default=2)
    p.add_argument("--timeout", type=int, default=120)
    a = p.parse_args()
    if a.repetitions < 2:
        p.error("at least two repetitions required")
    root = Path(a.output)
    root.mkdir(parents=True, exist_ok=False)
    records = []
    order = []
    rng = random.Random(20261216)
    plan = [
        (m, n, mode, rep)
        for m in a.parties
        for n in a.sizes
        for mode in ("intersection", "difference")
        for rep in range(a.repetitions)
    ]
    rng.shuffle(plan)
    for m, n, mode, rep in plan:
        profiles = list(PROFILES)
        rng.shuffle(profiles)
        order.append(dict(parties=m, size=n, mode=mode, seed=rep, profiles=profiles))
        (root / "run-order.json").write_text(json.dumps(order, indent=2) + "\n")
        for profile in profiles:
            records.append(
                run_case(
                    root / f"m{m}_n{n}_{mode}_s{rep}_{profile}",
                    m,
                    n,
                    rep,
                    mode,
                    "partial",
                    a.threads,
                    timeout=a.timeout,
                    profile=profile,
                )
            )
    rows = summarize(records)
    (root / "summary.json").write_text(json.dumps(rows, indent=2) + "\n")
    with (root / "summary.csv").open("w", newline="") as f:
        keys = list(dict.fromkeys(k for row in rows for k in row))
        w = csv.DictWriter(f, fieldnames=keys)
        w.writeheader()
        w.writerows(rows)
    print(
        json.dumps(
            dict(
                native_runs=len(records),
                all_correct=all(r["correct"] for r in records),
                profiles=list(PROFILES),
            )
        ),
        flush=True,
    )


if __name__ == "__main__":
    main()
