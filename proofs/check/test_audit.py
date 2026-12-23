"""Negative controls. Run under lake env, without modifying the real proof tree."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

from check import ROOT, check_index, check_manuscript, check_modules, inspect_build


class AuditTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.modules, cls.decls = inspect_build()
        cls.index = (ROOT / "INDEX.md").read_text()

    def test_orphan(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for mod in self.modules | {"ABS.Orphan"}:
                path = root.joinpath(*mod.split(".")).with_suffix(".lean")
                path.parent.mkdir(exist_ok=True, parents=True)
                path.touch()
            with self.assertRaisesRegex(ValueError, "unimported modules.*ABS.Orphan"):
                check_modules(root, self.modules)

    def reject(self, files, message):
        # These modules shadow ABS only for this subprocess. Intentionally use
        # plain Lean so the axiom audit is exercised even without warnings-as-errors.
        with tempfile.TemporaryDirectory() as tmp:
            env = dict(os.environ, LEAN_PATH=tmp + os.pathsep + os.environ["LEAN_PATH"])
            for name, source in files.items():
                Path(tmp, name + ".lean").write_text(source)
                subprocess.run(["lean", "-o", name + ".olean", name + ".lean"],
                               cwd=tmp, env=env, check=True, stdout=subprocess.PIPE)
            result = subprocess.run(["lean", str(ROOT / "check/Audit.lean")], cwd=tmp,
                                    env=env, text=True, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT)
            self.assertNotEqual(result.returncode, 0, result.stdout)
            self.assertIn("unapproved axiom: " + message, result.stdout)

    def test_placeholder(self):
        for term in ("sorry", "admit"):
            with self.subTest(term=term):
                self.reject({"ABS": f"theorem unfinished : False := by {term}\n"}, "sorryAx")

    def test_transitive_axiom(self):
        self.reject({"Support": "axiom invented : False\ntheorem helper : False := invented\n",
                     "ABS": "import Support\ntheorem apparentlyProved : False := helper\n"},
                    "invented")

    def test_missing_or_mismatched_claim(self):
        name = "ABS.System.zero_equations"
        for other in ("ABS.missing", "ABS.Examples.scalar_unique"):
            with self.subTest(other=other), self.assertRaises(ValueError):
                check_index(self.index.replace(name, other), self.decls)
        without_zero = "\n".join(s for s in self.index.splitlines() if "| zero |" not in s)
        with self.assertRaisesRegex(ValueError, "missing index entries"):
            check_index(without_zero, self.decls)

    def test_pending_policy(self):
        # Exercise rejection even when every real entry is already checked.
        original = next(row for row in self.index.splitlines() if row.startswith("| 4.2 |"))
        pending = "| 4.2 | pending | - | - | Temporary gap | /issues/94 |"
        incomplete = self.index.replace(original, pending)
        self.assertIn("4.2", check_index(incomplete, self.decls))
        with self.assertRaisesRegex(ValueError, "pending manuscript entries"):
            check_index(incomplete, self.decls, final=True)

    def test_changed_manuscript(self):
        source = (ROOT.parent / "paper.tex").read_bytes()
        with self.assertRaisesRegex(ValueError, "indexed manuscript differs"):
            check_manuscript(self.index, source + b"changed")


if __name__ == "__main__":
    unittest.main(verbosity=2)
