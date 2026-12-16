"""Validate stored exact-output records without rerunning cryptography."""

import argparse, hashlib, json, statistics
from pathlib import Path


def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def verify(root):
    failures = list(Path(root).rglob("failure.json"))
    assert not failures, failures
    records = []
    for path in sorted(Path(root).rglob("result.json")):
        r = json.loads(path.read_text())
        d = path.parent
        c = r["config"]
        m = c["parties"]
        inputs = []
        for i in range(1, m + 1):
            p = d / f"P{i}.txt"
            assert sha(p) == c["input_sha256"][f"P{i}"], p
            rows = p.read_text().splitlines()
            assert len(rows) == len(set(rows)), p
            inputs.append(set(rows))
        expected = set.intersection(*inputs[:-1])
        expected = (
            (expected & inputs[-1]) if c["mode"] == "intersection" else (expected - inputs[-1])
        )
        p = d / "output.txt"
        assert sha(p) == r["output_sha256"], p
        rows = p.read_text().splitlines()
        assert len(rows) == len(set(rows)) and set(rows) == expected, path
        assert r["correct"] and r["false_positives"] == r["false_negatives"] == 0, path
        assert len(r["roles"]) == m and {x["role"] for x in r["roles"]} == set(
            range(1, m + 1)
        ), path
        assert (
            sum(x["sent_bytes"] for x in r["roles"])
            == sum(x["received_bytes"] for x in r["roles"])
            == r["sent_bytes"]
            == r["received_bytes"]
        ), path
        assert all(
            x["core_seconds"] >= 0 and x["sent_bytes"] >= 0 and x["received_bytes"] >= 0
            for x in r["roles"]
        ), path
        assert r["core_seconds"] == max(x["core_seconds"] for x in r["roles"]), path
        records.append(
            dict(
                path=str(path),
                parties=m,
                size=c["nominal_size"],
                mode=c["mode"],
                seconds=r["core_seconds"],
                sent_bytes=r["sent_bytes"],
                binary_sha256=c["binary_sha256"],
            )
        )
    assert records, "No native execution records found"
    return dict(
        verified_runs=len(records),
        all_outputs_exact=True,
        all_traffic_balanced=True,
        records=records,
    )


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("root")
    p.add_argument("--output")
    p.add_argument("--expected-runs", type=int)
    a = p.parse_args()
    result = verify(a.root)
    if a.expected_runs is not None:
        assert result["verified_runs"] == a.expected_runs, result["verified_runs"]
    if a.output:
        Path(a.output).write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps({k: v for k, v in result.items() if k != "records"}))
