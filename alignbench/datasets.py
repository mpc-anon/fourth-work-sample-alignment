"""Public seeded test data; cryptographic coins never use this seed."""

import hashlib, random

CASES = (
    "partial",
    "identical",
    "disjoint",
    "empty_first",
    "empty_pivot",
    "empty_last",
    "unequal",
    "all_empty",
    "no_common_prefix",
)


def generate(m, n, seed=1, case="partial"):
    if not 3 <= m <= 32 or n < 0 or case not in CASES:
        raise ValueError("invalid dataset parameters")
    rng = random.Random(seed)

    def item(x):
        return hashlib.sha256(f"fourth-work/{seed}/{x}".encode()).hexdigest()[:32]

    common = [item(f"common/{k}") for k in range(n // 2)]
    sets = []
    for i in range(m):
        if case == "identical":
            values = [item(f"identical/{k}") for k in range(n)]
        elif case == "disjoint":
            values = [item(f"private/{i}/{k}") for k in range(n)]
        else:
            base = common if i < m - 1 else common[: len(common) // 2]
            target = n if case != "unequal" else n * (i + 1) // m
            values = base[:target] + [
                item(f"private/{i}/{k}") for k in range(max(0, target - len(base)))
            ]
        if (
            case == "all_empty"
            or (case == "empty_first" and i == 0)
            or (case == "empty_pivot" and i == 1)
            or (case == "empty_last" and i == m - 1)
        ):
            values = []
        if case == "no_common_prefix" and i == m - 2:
            values = [item(f"isolated/{k}") for k in range(n)]
        rng.shuffle(values)
        sets.append(values)
    return sets


def oracle(sets, mode):
    if mode not in ("intersection", "difference"):
        raise ValueError("invalid mode")
    a = set(sets[0])
    for s in sets[1:-1]:
        a.intersection_update(s)
    return a.intersection(sets[-1]) if mode == "intersection" else a.difference(sets[-1])
