from pathlib import Path
import sys
import unittest
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))

from api_regression_qualification import (
    MODES,
    QualificationSummary,
    expected_invocations,
    qualify,
)


ROOT = Path(__file__).resolve().parents[1]
CORPUS = ROOT / "tests/fixtures/api-regression"


class QualificationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.summary = qualify(CORPUS, ROOT)

    def test_matrix_derived_invocation_count_and_exact_ids(self):
        self.assertEqual(180, expected_invocations(36))
        self.assertEqual(36, self.summary.unique_case_count)
        self.assertEqual(180, self.summary.expected_invocations)
        self.assertEqual(180, self.summary.attempted_invocations)
        self.assertEqual(180, self.summary.completed_invocations)
        self.assertEqual(0, self.summary.skipped_invocations)
        self.assertEqual(0, self.summary.unexpected_failures)
        self.assertEqual(180, self.summary.successful_invocations + self.summary.expected_refusals)
        self.assertEqual(set(MODES), set(self.summary.mode_counts))
        self.summary.validate()

    def test_resource_and_identity_fields_are_present(self):
        self.assertGreater(self.summary.wall_seconds, 0.0)
        self.assertGreater(self.summary.peak_rss_kib, 0)
        self.assertTrue(self.summary.solver_commit)
        self.assertTrue(self.summary.solver_source_commit)
        self.assertEqual(
            {"libaffine_bundle_solver.so", "libcertified_solver.so", "libstatus_verifier.so"},
            set(self.summary.binary_sha256),
        )
        self.assertIn("OPENBLAS_NUM_THREADS", self.summary.thread_configuration)
        self.assertTrue(
            all("/" not in (item.get("library") or "") for item in self.summary.blas)
        )

    def test_zero_or_missing_mode_summary_is_rejected(self):
        payload = self.summary.to_dict()
        payload["completed_invocations"] = 0
        payload["mode_counts"] = {"combined_default": 0}
        broken = QualificationSummary.from_dict(payload)
        with self.assertRaisesRegex(ValueError, "completed|mode"):
            broken.validate()

    def test_outcome_counts_and_previous_v1_report(self):
        payload = self.summary.to_dict()
        payload["unexpected_failures"] = 1
        with self.assertRaisesRegex(ValueError, "outcome counts"):
            QualificationSummary.from_dict(payload).validate()
        for key in ("unexpected_failures", "successful_invocations", "expected_refusals"):
            del payload[key]
        restored = QualificationSummary.from_dict(payload)
        restored.validate()
        self.assertEqual(self.summary, restored)

    def test_resource_failure_is_never_a_completed_case(self):
        with patch("api_regression_qualification.invoke_legacy", return_value=(2, None)):
            with self.assertRaisesRegex(RuntimeError, "legacy_diagnostic: return code 2"):
                qualify(CORPUS, ROOT)
        with patch("api_regression_qualification.call_combined",
                   return_value=SimpleNamespace(return_code=2)):
            with self.assertRaisesRegex(RuntimeError, "combined_default: return code 2"):
                qualify(CORPUS, ROOT)

    def test_reject_failed_or_incomplete_status_histograms(self):
        for counts in ({"FAIL": 36}, {"UNIQUE": 35}, {"UNKNOWN": 36}):
            payload = self.summary.to_dict()
            payload["mode_status_counts"]["combined_tight_quality"] = counts
            with self.assertRaisesRegex(ValueError, "invalid status counts"):
                QualificationSummary.from_dict(payload).validate()

    def test_separate_workflow_declares_schedule_main_manual_and_exact_counts(self):
        workflow = (ROOT / ".github/workflows/api-regression-qualification.yml").read_text()
        for required in (
            "branches: [main]",
            "schedule:",
            "workflow_dispatch:",
            "36 cases / 180 invocations / portable GCC",
            "--expect-unique-cases 36",
            "payload['completed_invocations'] == 180",
            "if-no-files-found: error",
        ):
            self.assertIn(required, workflow)


if __name__ == "__main__":
    unittest.main()
