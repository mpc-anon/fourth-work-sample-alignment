"""Check repository links and the pinned dependency archives before a run."""

import hashlib, json, re
from pathlib import Path
from urllib.parse import unquote

ROOT = Path(__file__).resolve().parents[1]


def main():
    errors = []
    links = 0
    for doc in ROOT.rglob("*.md"):
        if any(x in doc.parts for x in (".git", "results", "__pycache__")):
            continue
        for target in re.findall(r"\[[^\]]*\]\(([^)]+)\)", doc.read_text(encoding="utf8")):
            if re.match(r"^[a-z]+:", target) or target.startswith("#"):
                continue
            target = unquote(target.split("#", 1)[0].strip("<>"))
            links += 1
            if target and not (doc.parent / target).exists():
                errors.append(f"{doc.relative_to(ROOT)}: {target}")
    catalog = json.loads((ROOT / "examples/catalog.json").read_text(encoding="utf8"))
    for entry in catalog["entries"]:
        for key in ("guide", "records"):
            if not (ROOT / entry[key]).exists():
                errors.append("catalog path: " + entry[key])
    manifest = json.loads((ROOT / "manifest.json").read_text(encoding="utf8"))
    for name, digest in manifest["archives"].items():
        if hashlib.sha256((ROOT / "vendor" / name).read_bytes()).hexdigest() != digest:
            errors.append("archive digest: " + name)
    if errors:
        raise SystemExit("\n".join(errors))
    print(
        json.dumps(
            dict(passed=True, local_document_links=links, pinned_archives=len(manifest["archives"]))
        )
    )


if __name__ == "__main__":
    main()
