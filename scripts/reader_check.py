"""Tiny reader acceptance: real native roles and explicit expected outputs."""

import argparse, json, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from alignbench.run import run_case


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--output", required=True)
    p.add_argument(
        "--profiles",
        nargs="+",
        choices=["baseline", "parallel", "precomputed", "optimized"],
        default=["baseline", "optimized"],
    )
    a = p.parse_args()
    root = Path(a.output)
    root.mkdir(parents=True, exist_ok=False)
    results = []
    for profile in a.profiles:
        for mode in ("intersection", "difference"):
            result = run_case(
                root / f"{profile}-{mode}", 4, 8, 1, mode, threads=2, timeout=30, profile=profile
            )
            assert result["actual_count"] == 2 and result["correct"] and result["traffic_balanced"]
            results.append(
                dict(
                    profile=profile,
                    mode=mode,
                    correct=result["correct"],
                    actual_count=result["actual_count"],
                )
            )
    report = dict(
        passed=True,
        native_executions=len(results),
        parties=4,
        identifiers_per_party=8,
        expected_output_count_per_query=2,
        results=results,
    )
    (root / "complete.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report), flush=True)


if __name__ == "__main__":
    main()
