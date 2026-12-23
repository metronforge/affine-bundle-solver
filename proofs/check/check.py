"""Check the Lean environment and the manuscript index after lake build."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
# Required keys are independent of the editable progress table.
PAPER = "2.1 2.2 2.3 3.1 3.3 3.4 4.1 4.2 4.3 5.1 5.2".split()
BASIS = "zero rows pairing left-null unique difference line infinite inconsistent statuses".split()
GEOMETRY = (
    "riesz affine minimum single rank projector growth sequence bridge "
    "transport translated residual defect dyadic constant kernel extension probe signature update"
).split()
RANK = (
    "adjoint transpose frobenius row-errors gram composition perturbation norm-example "
    "two-pass complement distance orthonormal column trace-error trace-bound independence "
    "empty-selection full-example boundary"
).split()
SCREENING = (
    "columns covariance normal independent degenerate nonzero normalized joint "
    "entry statistic disk exact-screen two-probe zero-threshold"
).split()
CERTIFICATES = (
    "cost frozen asymmetry attainment empty-class wide infimum lu selected unselected "
    "lu-unique local null solutions coeff rhs false-zero dual-pair cancel pivot-cost "
    "dual-bound zero-pivot-row status-bound profile instances signed-row representative "
    "signed-example approach left-support dense"
).split()


def inspect_build():
    result = subprocess.run(["lean", str(ROOT / "check/Audit.lean")],
                            text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    modules, declarations = set(), {}
    for line in result.stdout.splitlines():
        match line.split("\t"):
            case ["module", name]:
                modules.add(name)
            case ["decl", name, kind, signature]:
                declarations[name] = (kind, signature)
            case _:
                print(line)
    if result.returncode:
        raise ValueError("Lean audit failed")
    return modules, declarations


def check_modules(root, modules):
    # Compare source files against what importing ABS actually loaded. A stale
    # .olean in the build directory is not evidence that the root imports it.
    sources = set()
    for entry in root.iterdir():
        if entry.name == ".lake":
            continue
        for p in entry.rglob("*.lean") if entry.is_dir() else [entry]:
            if p.suffix == ".lean" and p != root / "check/Audit.lean":
                sources.add(".".join(p.relative_to(root).with_suffix("").parts))
    if "ABS" not in modules or sources != modules:
        raise ValueError(f"unimported modules {sorted(sources - modules)}, "
                         f"unexpected modules {sorted(modules - sources)}")


def type_key(key, name, declaration):
    # Detect accidental remapping and signature drift across builds of the pinned compiler.
    kind, signature = declaration
    data = f"{key} {name} {kind} {signature}"
    return hashlib.sha256(data.encode()).hexdigest()[:12]


def check_index(index, declarations, *, final=False):
    required, seen, pending, used = set(PAPER + BASIS + GEOMETRY + RANK + SCREENING + CERTIFICATES), set(), [], set()
    for line in index.splitlines():
        if not line.startswith("| "):
            continue
        key, state, name, pin, scope, work = (c.strip() for c in line.strip("|").split("|"))
        if key == "Key":
            continue
        if key in seen or key not in required or not scope or "/issues/" not in work:
            raise ValueError(f"invalid, duplicate or incomplete index row: {key}")
        seen.add(key)
        if state == "pending" and key in PAPER:
            if (name, pin) != ("-", "-"):
                raise ValueError(f"{key}: pending rows cannot claim a declaration")
            pending.append(key)
            continue
        name = name.strip("`")
        kind = "definition" if key == "2.1" else "theorem"
        if state != "checked" or name in used or name not in declarations:
            raise ValueError(f"{key}: missing, reused or unchecked declaration {name}")
        used.add(name)
        entry = declarations[name]
        if entry[0] != kind:
            raise ValueError(f"{key}: expected a {kind}")
        actual = type_key(key, name, entry)
        if pin != actual:
            raise ValueError(f"{key}: signature mismatch for {name}, observed {actual}")
    if seen != required:
        raise ValueError(f"missing index entries: {sorted(required - seen)}")
    if final and pending:
        raise ValueError(f"pending manuscript entries: {', '.join(pending)}")
    return pending


def check_manuscript(index, source):
    digest = hashlib.sha256(source).hexdigest()
    if not re.search(rf"^Manuscript SHA-256 +`{digest}`$", index, re.M):
        raise ValueError("the indexed manuscript differs from paper.tex")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--final", action="store_true", help="require complete manuscript coverage")
    args = parser.parse_args()
    modules, declarations = inspect_build()
    check_modules(ROOT, modules)
    index = (ROOT / "INDEX.md").read_text()
    pending = check_index(index, declarations, final=args.final)
    if args.final:
        check_manuscript(index, (ROOT.parent / "paper.tex").read_bytes())
    print(f"{len(modules)} modules, {len(BASIS)} foundation results, "
          f"{len(GEOMETRY)} geometry results, {len(RANK)} rank results, "
          f"{len(SCREENING)} screening results, "
          f"{len(CERTIFICATES)} certificate and closure results, "
          f"{len(PAPER) - len(pending)}/{len(PAPER)} manuscript entries checked")
    if pending:
        print("pending:", ", ".join(pending))


if __name__ == "__main__":
    try:
        main()
    except ValueError as exc:
        raise SystemExit(str(exc)) from exc
