import pathlib
import sys
import tempfile
import unittest
from unittest.mock import patch
from types import SimpleNamespace
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from tools.qucs_export import export

class ExportTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = pathlib.Path(self.tmp.name)
        self.editor = self.root / "editor"
        self.sch = self.root / "test.sch"
        self.out = self.root / "test.cir"
        self.editor.touch()
        self.sch.touch()

    def test_export(self):
        def run(args, **kwargs):
            self.assertIn("--ngspice", args)
            pathlib.Path(args[-1]).write_text("Test circuit\n.end\n")
            return SimpleNamespace(returncode=0, stderr="")
        with patch("tools.qucs_export.subprocess.run", side_effect=run):
            self.assertEqual(export(self.editor, self.sch, self.out), self.out.resolve())
        self.assertIn(".end", self.out.read_text())

    def test_no_overwrite(self):
        self.out.write_text("original")
        with self.assertRaises(FileExistsError):
            export(self.editor, self.sch, self.out)
        self.assertEqual(self.out.read_text(), "original")

    def test_empty_output(self):
        with patch("tools.qucs_export.subprocess.run", return_value=SimpleNamespace(returncode=0, stderr="")):
            with self.assertRaises(RuntimeError):
                export(self.editor, self.sch, self.out)
        self.assertFalse(self.out.exists())

    def test_invalid_extension(self):
        with self.assertRaises(ValueError):
            export(self.editor, self.sch, self.root / "bad.txt")

    def test_engine_failure(self):
        with patch("tools.qucs_export.subprocess.run", return_value=SimpleNamespace(returncode=1, stderr="failed")):
            with self.assertRaises(RuntimeError):
                export(self.editor, self.sch, self.out)

if __name__ == "__main__":
    unittest.main(verbosity=2)
