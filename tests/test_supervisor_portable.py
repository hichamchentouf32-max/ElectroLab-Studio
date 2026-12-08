import os
import pathlib
import subprocess
import sys
import tempfile
import unittest

core = pathlib.Path(sys.argv.pop(1)).resolve(strict=True)
engine = pathlib.Path(sys.argv.pop(1)).resolve(strict=True)

class Supervisor(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.net = pathlib.Path(self.tmp.name) / "fixture.cir"

    def execute(self, mode, expected, executable=engine, **kwargs):
        self.net.write_text(mode)
        p = subprocess.run([str(core), str(executable), str(self.net)], capture_output=True, text=True, timeout=10, **kwargs)
        self.assertEqual(p.returncode, expected, p.stdout + p.stderr)
        return p

    def test_success(self):
        self.execute("success", 0)

    def test_failure(self):
        self.execute("failure", 4)

    def test_missing(self):
        self.execute("success", 3, executable=self.net.parent / "missing-engine")

    def test_timeout(self):
        p = self.execute("sleep", 124, env=dict(os.environ, ELECTROLAB_TIMEOUT_MS="200"))
        self.assertIn("timed out", p.stderr)

    def test_cancel(self):
        p = self.execute("sleep", 130, input="cancel\n")
        self.assertIn("cancelled", p.stderr)

    def test_recovery_after_failure_timeout_cancel(self):
        self.execute("failure", 4)
        self.execute("success", 0)
        self.execute("sleep", 124, env=dict(os.environ, ELECTROLAB_TIMEOUT_MS="200"))
        self.execute("success", 0)
        self.execute("sleep", 130, input="cancel\n")
        self.execute("success", 0)

    def test_missing_netlist(self):
        p = subprocess.run([str(core), str(engine), str(self.net)], capture_output=True, text=True, timeout=10)
        self.assertEqual(p.returncode, 2)

if __name__ == "__main__":
    unittest.main(verbosity=2)
