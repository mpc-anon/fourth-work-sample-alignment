"""Launch separate native crypto processes; validate only after completion."""

import argparse, hashlib, json, os, platform, socket, subprocess, time
from pathlib import Path
from .datasets import generate, oracle, CASES


def fingerprint(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def ephemeral_port_range():
    path = Path("/proc/sys/net/ipv4/ip_local_port_range")
    if path.exists():
        low, high = map(int, path.read_text().split())
        return low, high
    # The validated runtime is Linux; this fallback keeps host-side helpers
    # outside the usual Windows/macOS dynamic range.
    return 49152, 65535


def free_ports(count):
    # Check-and-close alone is insufficient if future listeners overlap the
    # kernel's client port pool. Mesh clients can occupy an unbound listener
    # port between this probe and the later role's bind().
    low, high = ephemeral_port_range()
    ranges = [(12000, min(low, 65000)), (max(high + 1, 12000), 65000)]
    for begin, end in ranges:
        for base in range(begin, end - count + 1, count):
            socks = []
            try:
                for port in range(base, base + count):
                    sock = socket.socket()
                    socks.append(sock)
                    sock.bind(("127.0.0.1", port))
                return base
            except OSError:
                pass
            finally:
                for sock in socks:
                    sock.close()
    raise RuntimeError("no listener range outside the system ephemeral port pool")


def run_case(
    out,
    m=4,
    n=64,
    seed=1,
    mode="intersection",
    case="partial",
    threads=2,
    cap=262144,
    timeout=600,
    profile="baseline",
):
    if profile not in ("baseline", "parallel", "precomputed", "optimized"):
        raise ValueError("invalid profile")
    sets = generate(m, n, seed, case)
    if mode not in ("intersection", "difference") or threads < 1 or cap < 1 or timeout <= 0:
        raise ValueError("invalid run parameters")
    binary = os.environ.get("ALIGN_BINARY", "/opt/align-build/align_native")
    digest = fingerprint(binary)  # Fail before creating an incomplete record if binary is missing.
    out = Path(out).resolve()
    out.mkdir(parents=True, exist_ok=False)
    for i, s in enumerate(sets, 1):
        (out / f"P{i}.txt").write_text("".join(x + "\n" for x in s))
    sizes = list(map(len, sets))
    expected = oracle(sets, mode)
    root = Path(__file__).resolve().parents[1]
    cpuinfo = Path("/proc/cpuinfo")
    cpu_model = (
        next(
            (
                line.split(":", 1)[1].strip()
                for line in cpuinfo.read_text().splitlines()
                if line.startswith("model name")
            ),
            "not recorded",
        )
        if cpuinfo.exists()
        else platform.processor()
    )
    base = free_ports(m * (m - 1) // 2 + 1)
    config = dict(
        listener_base_port=base,
        system_ephemeral_ports=ephemeral_port_range(),
        profile=profile,
        cpu_model=cpu_model,
        logical_cpus=os.cpu_count(),
        available_cpus=len(os.sched_getaffinity(0)) if hasattr(os, "sched_getaffinity") else None,
        parties=m,
        sizes=sizes,
        nominal_size=n,
        seed=seed,
        mode=mode,
        case=case,
        threads=threads,
        cap=cap,
        backend="literal-batched-real-crypto",
        reconstruction="GMW-isZero-v1",
        computational_bits=128,
        field_bits=128,
        primitive_ssp=40,
        crypto_randomness="OS entropy",
        network=os.environ.get("ALIGN_NETWORK_PROFILE", "unshaped localhost TCP"),
        binary_sha256=digest,
        source_sha256={
            str(f.relative_to(root)): fingerprint(f)
            for f in sorted((root / "native").glob("*"))
            if f.is_file()
        },
        platform=platform.platform(),
        input_sha256={f"P{i}": fingerprint(out / f"P{i}.txt") for i in range(1, m + 1)},
        accounting="full fresh execution including base OTs; core excludes connection setup; no ideal oracles",
    )
    (out / "config.json").write_text(json.dumps(config, indent=2) + "\n")
    processes = []
    handles = []
    start = time.perf_counter()
    try:
        for role in range(1, m + 1):
            log = open(out / f"P{role}.log", "wb")
            handles.append(log)
            processes.append(
                subprocess.Popen(
                    [
                        binary,
                        str(role),
                        mode,
                        str(out),
                        ",".join(map(str, sizes)),
                        str(base),
                        str(threads),
                        str(cap),
                        profile,
                    ],
                    stdout=log,
                    stderr=subprocess.STDOUT,
                )
            )
        deadline = time.monotonic() + timeout
        while any(p.poll() is None for p in processes):
            if any(p.poll() not in (None, 0) for p in processes):
                raise RuntimeError("native role failed; inspect logs")
            if time.monotonic() > deadline:
                raise TimeoutError("native execution timed out")
            time.sleep(0.02)
        if any(p.returncode for p in processes):
            raise RuntimeError("native role failed")
    except Exception as e:
        for h in handles:
            h.flush()
        tails = {
            f"P{i}": (out / f"P{i}.log").read_text(errors="replace")[-8000:]
            for i in range(1, len(processes) + 1)
        }
        print(json.dumps(dict(native_failure=str(e), role_log_tails=tails)), flush=True)
        (out / "failure.json").write_text(
            json.dumps(
                dict(error=str(e), role_log_tails=tails, wall_seconds=time.perf_counter() - start)
            )
        )
        raise
    finally:
        for p in processes:
            if p.poll() is None:
                p.kill()
                p.wait()
        for h in handles:
            h.close()
    roles = [json.loads((out / f"P{i}.json").read_text()) for i in range(1, m + 1)]
    lines = (out / "output.txt").read_text().splitlines()
    actual = set(lines)
    report = dict(
        correct=actual == expected and len(lines) == len(actual),
        expected_count=len(expected),
        actual_count=len(actual),
        false_positives=len(actual - expected),
        false_negatives=len(expected - actual),
        wall_seconds=time.perf_counter() - start,
        core_seconds=max(r["core_seconds"] for r in roles),
        sent_bytes=sum(r["sent_bytes"] for r in roles),
        received_bytes=sum(r["received_bytes"] for r in roles),
        max_role_rss_kib=max(r["peak_rss_kib"] for r in roles),
        roles=roles,
        config=config,
        output_sha256=fingerprint(out / "output.txt"),
    )
    report["traffic_balanced"] = report["sent_bytes"] == report["received_bytes"]
    (out / "result.json").write_text(json.dumps(report, indent=2) + "\n")
    if not report["correct"] or not report["traffic_balanced"]:
        raise AssertionError("correctness or traffic accounting failed")
    print(
        json.dumps(
            {k: report[k] for k in ("correct", "actual_count", "core_seconds", "sent_bytes")}
        ),
        flush=True,
    )
    return report


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--output", required=True)
    p.add_argument(
        "--profile",
        choices=["baseline", "parallel", "precomputed", "optimized"],
        default="optimized",
    )
    p.add_argument("--parties", type=int, default=4)
    p.add_argument("--size", type=int, default=64)
    p.add_argument("--seed", type=int, default=1)
    p.add_argument("--mode", choices=["intersection", "difference"], default="intersection")
    p.add_argument("--case", choices=CASES, default="partial")
    p.add_argument("--threads", type=int, default=2)
    p.add_argument("--cap", type=int, default=262144)
    p.add_argument("--timeout", type=float, default=600)
    a = p.parse_args()
    run_case(
        a.output, a.parties, a.size, a.seed, a.mode, a.case, a.threads, a.cap, a.timeout, a.profile
    )


if __name__ == "__main__":
    main()
