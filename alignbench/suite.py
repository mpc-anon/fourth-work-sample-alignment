"""Repeated measured executions; failures stop the suite and remain on disk."""

import argparse, csv, json, statistics
from pathlib import Path
from .run import run_case
from .datasets import CASES


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--output", required=True)
    p.add_argument(
        "--profile",
        choices=["baseline", "parallel", "precomputed", "optimized"],
        default="optimized",
    )
    p.add_argument("--parties", nargs="+", type=int, default=[3, 4, 5])
    p.add_argument("--sizes", nargs="+", type=int, default=[16, 64, 256])
    p.add_argument("--repetitions", type=int, default=3)
    p.add_argument("--correctness-only", action="store_true")
    p.add_argument("--threads", type=int, default=2)
    a = p.parse_args()
    if a.repetitions < 1:
        p.error("positive repetitions required")
    root = Path(a.output)
    root.mkdir(parents=True, exist_ok=False)
    rows = []
    try:
        for m in a.parties:
            for n in a.sizes:
                for case in CASES if a.correctness_only else ["partial"]:
                    for mode in ("intersection", "difference"):
                        group = []
                        for rep in range(a.repetitions):
                            result = run_case(
                                root / f"m{m}_n{n}_{case}_{mode}_{rep}",
                                m,
                                n,
                                rep,
                                mode,
                                case,
                                a.threads,
                                profile=a.profile,
                            )
                            group.append(result)
                        times = [r["core_seconds"] for r in group]
                        rows.append(
                            dict(
                                parties=m,
                                size=n,
                                case=case,
                                mode=mode,
                                repetitions=len(group),
                                mean_seconds=statistics.mean(times),
                                median_seconds=statistics.median(times),
                                sd_seconds=statistics.stdev(times) if len(times) > 1 else None,
                                mean_sent_bytes=statistics.mean(r["sent_bytes"] for r in group),
                                all_correct=all(r["correct"] for r in group),
                            )
                        )
                        (root / "summary.json").write_text(json.dumps(rows, indent=2) + "\n")
    except Exception as e:
        (root / "failure.json").write_text(json.dumps(dict(error=str(e))))
        raise
    if rows:
        with (root / "summary.csv").open("w", newline="") as f:
            w = csv.DictWriter(f, fieldnames=list(rows[0]))
            w.writeheader()
            w.writerows(rows)


if __name__ == "__main__":
    main()
