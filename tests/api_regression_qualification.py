"""Broader, separately scheduled qualification of the frozen 36-case corpus."""

from __future__ import annotations

import argparse
from collections import Counter
from dataclasses import asdict, dataclass
import json
import math
import os
from pathlib import Path
import resource
import shlex
import subprocess
import time
from typing import Any

from api_regression_binding import invoke_legacy, load_library
from api_regression_corpus import discover_cases, load_manifest, sha256_file
from api_regression_decisions import policy_variants
from api_regression_runner import STATUS, call_combined


MODES = (
    "legacy_diagnostic",
    "combined_default",
    "combined_tight_compatibility",
    "combined_wide_rank_band",
    "combined_tight_quality",
)


def expected_invocations(unique_cases: int) -> int:
    return unique_cases * len(MODES)


@dataclass(frozen=True)
class QualificationSummary:
    schema: str
    unique_case_ids: tuple[str, ...]
    unique_case_count: int
    expected_invocations: int
    attempted_invocations: int
    completed_invocations: int
    successful_invocations: int
    expected_refusals: int
    unexpected_failures: int
    skipped_invocations: int
    mode_counts: dict[str, int]
    mode_status_counts: dict[str, dict[str, int]]
    wall_seconds: float
    peak_rss_kib: int
    compiler: str
    blas: list[dict[str, Any]]
    thread_configuration: dict[str, str]
    solver_commit: str
    solver_source_commit: str
    abs_apps_source_commit: str
    binary_sha256: dict[str, str]

    def validate(self) -> None:
        if self.unique_case_count != 36 or len(self.unique_case_ids) != 36 or len(set(self.unique_case_ids)) != 36:
            raise ValueError(f"unique case count/IDs invalid: {self.unique_case_count}")
        required = expected_invocations(self.unique_case_count)
        if self.expected_invocations != required:
            raise ValueError(
                f"expected invocation declaration {self.expected_invocations} != {required}"
            )
        if self.attempted_invocations != required or self.completed_invocations != required:
            raise ValueError(
                f"attempted/completed invocations {self.attempted_invocations}/"
                f"{self.completed_invocations} != {required}"
            )
        if self.skipped_invocations:
            raise ValueError(f"skipped invocations: {self.skipped_invocations}")
        if set(self.mode_counts) != set(MODES):
            raise ValueError(f"missing/extra qualification mode: {sorted(self.mode_counts)}")
        if set(self.mode_status_counts) != set(MODES):
            raise ValueError("missing/extra mode status counts")
        refusals = 0
        for mode in MODES:
            observed = self.mode_status_counts[mode]
            allowed = {"1", "2", "3", "5"} if mode == "legacy_diagnostic" else {
                "UNIQUE", "INFINITE", "INCONSISTENT", "UNDECIDABLE"
            }
            if (not set(observed) <= allowed or
                    any(type(n) is not int or n < 0 for n in observed.values()) or
                    sum(observed.values()) != self.unique_case_count):
                raise ValueError(f"{mode}: invalid status counts {observed}")
            refused = observed.get("5" if mode == "legacy_diagnostic" else "UNDECIDABLE", 0)
            if refused == self.unique_case_count:
                raise ValueError(f"{mode}: no point status established on any case")
            refusals += refused
            if self.mode_counts[mode] != self.unique_case_count:
                raise ValueError(f"mode {mode} completed {self.mode_counts[mode]} cases")
        if (self.unexpected_failures != 0 or self.expected_refusals != refusals or
                self.successful_invocations != required - refusals):
            raise ValueError("inconsistent qualification outcome counts")
        if self.wall_seconds <= 0.0 or self.peak_rss_kib <= 0:
            raise ValueError("resource measurements are absent")
        if not self.solver_commit or not self.solver_source_commit or not self.binary_sha256:
            raise ValueError("source/binary identities are absent")

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)

    @classmethod
    def from_dict(cls, payload: dict[str, Any]):
        fields = dict(payload)
        fields["unique_case_ids"] = tuple(fields["unique_case_ids"])
        # Older v1 reports contain only the per-mode status histograms.
        if not {"successful_invocations", "expected_refusals", "unexpected_failures"} & fields.keys():
            counts = fields["mode_status_counts"].values()
            refused = sum(c.get("5", 0) + c.get("UNDECIDABLE", 0) for c in counts)
            failed = sum(c.get("4", 0) + c.get("FAIL", 0) for c in counts)
            fields.update(successful_invocations=fields["completed_invocations"] - refused - failed,
                          expected_refusals=refused, unexpected_failures=failed)
        return cls(**fields)


def _git(repository: Path, *arguments: str) -> str:
    return subprocess.check_output(
        ["git", *arguments], cwd=repository, text=True
    ).strip()


def _compiler_identity() -> str:
    command = shlex.split(os.environ.get("CC", "cc")) + ["--version"]
    return subprocess.check_output(command, text=True).splitlines()[0]


def _blas_identity() -> list[dict[str, Any]]:
    try:
        from threadpoolctl import threadpool_info
    except ImportError:
        return [{"status": "threadpoolctl unavailable"}]
    keep = ("user_api", "internal_api", "prefix", "version", "num_threads")
    identities = []
    for item in threadpool_info():
        identity = {key: item.get(key) for key in keep}
        identity["library"] = Path(item["filepath"]).name if item.get("filepath") else None
        identities.append(identity)
    return identities


def qualify(fixture_root: Path, repository: Path) -> QualificationSummary:
    started = time.perf_counter()
    cases = discover_cases(fixture_root, load_manifest(fixture_root))
    library = load_library(repository)
    policies = policy_variants(library)
    counts = {mode: 0 for mode in MODES}
    statuses = {mode: Counter() for mode in MODES}
    attempted = completed = skipped = point_answers = refusals = 0
    for case in cases:
        legacy_status = None
        for mode in MODES:
            attempted += 1
            label = f"{case.case_id}/{mode}"
            if mode == "legacy_diagnostic":
                code, result = invoke_legacy(library, case.A, case.b)
                if code:
                    raise RuntimeError(f"{label}: return code {code}")
                meta = result.router_meta
                status = str(int(meta[0]))
                name = legacy_status = STATUS.get(meta[0])
                raw_class = STATUS.get(meta[9])
                rank, lo, hi, error = meta[2], meta[3], meta[4], meta[10]
                quality = policies["default"].quality_threshold
            else:
                policy_name = mode.removeprefix("combined_")
                policy = policies[policy_name]
                observation = call_combined(case, policy, library=library)
                if observation.return_code:
                    raise RuntimeError(f"{label}: return code {observation.return_code}")
                op = observation.operational
                name = status = op.status
                raw_class = op.raw_class
                rank, (lo, hi), error = op.rank, op.rank_interval, op.backward_error
                quality = policy.quality_threshold
                if observation.policy != policy.values():
                    raise RuntimeError(f"{label}: policy mismatch")
                if policy_name == "default" and name != legacy_status:
                    raise RuntimeError(f"{label}: legacy/default status mismatch")
            if name not in ("UNIQUE", "INFINITE", "INCONSISTENT", "UNDECIDABLE") or name != raw_class:
                raise RuntimeError(f"{label}: invalid status {name}/{raw_class}")
            if not 0 <= lo <= rank <= hi <= min(case.A.shape):
                raise RuntimeError(f"{label}: invalid rank interval {lo}/{rank}/{hi}")
            if name == "UNIQUE" and (rank != case.A.shape[1] or not 0 <= error <= quality):
                raise RuntimeError(f"{label}: invalid UNIQUE evidence")
            if name != "UNIQUE" and not math.isnan(error):
                raise RuntimeError(f"{label}: unexpected solution quality")
            # An admissible, validated UNDECIDABLE is a policy refusal.
            # An API failure aborts qualification before publishing a report.
            if name == "UNDECIDABLE":
                refusals += 1
            else:
                point_answers += 1
            completed += 1
            counts[mode] += 1
            statuses[mode][status] += 1
    binary_names = (
        "libaffine_bundle_solver.so", "libcertified_solver.so", "libstatus_verifier.so"
    )
    summary = QualificationSummary(
        schema="affine-bundle-solver-api-regression-qualification-v1",
        unique_case_ids=tuple(case.case_id for case in cases),
        unique_case_count=len(cases),
        expected_invocations=expected_invocations(len(cases)),
        attempted_invocations=attempted,
        completed_invocations=completed,
        successful_invocations=point_answers,
        expected_refusals=refusals,
        unexpected_failures=attempted - point_answers - refusals - skipped,
        skipped_invocations=skipped,
        mode_counts=counts,
        mode_status_counts={mode: dict(counter) for mode, counter in statuses.items()},
        wall_seconds=time.perf_counter() - started,
        peak_rss_kib=resource.getrusage(resource.RUSAGE_SELF).ru_maxrss,
        compiler=_compiler_identity(),
        blas=_blas_identity(),
        thread_configuration={
            name: os.environ.get(name, "unset")
            for name in (
                "OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "ABS_CERT_UNIQUE_THREADS",
                "MKL_NUM_THREADS", "VECLIB_MAXIMUM_THREADS"
            )
        },
        solver_commit=_git(repository, "rev-parse", "HEAD"),
        solver_source_commit=_git(
            repository, "log", "-1", "--format=%H", "--", "src", "include"
        ),
        abs_apps_source_commit="ae9b662d7f5755418aa80f31ade1fffcbefebafd",
        binary_sha256={name: sha256_file(repository / name) for name in binary_names},
    )
    summary.validate()
    return summary


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--fixture-root", type=Path, default=Path(__file__).parent / "fixtures/api-regression")
    parser.add_argument("--expect-unique-cases", type=int, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    repository = Path(__file__).resolve().parents[1]
    summary = qualify(args.fixture_root, repository)
    if summary.unique_case_count != args.expect_unique_cases:
        parser.error(
            f"expected {args.expect_unique_cases} unique cases, got {summary.unique_case_count}"
        )
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(summary.to_dict(), indent=2, sort_keys=True) + "\n")
    print(
        f"unique={summary.unique_case_count} expected={summary.expected_invocations} "
        f"attempted={summary.attempted_invocations} completed={summary.completed_invocations} "
        f"point_answers={summary.successful_invocations} refusals={summary.expected_refusals} "
        f"failures={summary.unexpected_failures} skipped={summary.skipped_invocations} wall={summary.wall_seconds:.6f}s "
        f"peak_rss={summary.peak_rss_kib}KiB"
    )


if __name__ == "__main__":
    main()
