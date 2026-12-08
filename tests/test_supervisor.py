import os, pathlib, subprocess, sys, tempfile, unittest
core = str(pathlib.Path(sys.argv.pop(1)).resolve())
@unittest.skipUnless(os.name == 'posix', 'POSIX fixture')
class Supervisor(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(); self.addCleanup(self.tmp.cleanup)
        self.root = pathlib.Path(self.tmp.name); self.net = self.root/'test.cir'; self.net.write_text('fixture\n.end\n')
    def engine(self, body):
        p = self.root/'engine'; p.write_text('#!/bin/sh\n'+body+'\n'); p.chmod(0o755); return str(p)
    def run_engine(self, engine, **kwargs):
        return subprocess.run([core, engine, str(self.net)], capture_output=True, text=True, timeout=5, **kwargs)
    def test_success(self): self.assertEqual(self.run_engine(self.engine('exit 0')).returncode, 0)
    def test_failure(self): self.assertEqual(self.run_engine(self.engine('exit 7')).returncode, 4)
    def test_missing(self): self.assertEqual(self.run_engine(str(self.root/'missing')).returncode, 3)
    def test_timeout(self): self.assertEqual(self.run_engine(self.engine('exec sleep 60'), env=dict(os.environ,ELECTROLAB_TIMEOUT_MS='100')).returncode, 124)
    def test_cancel(self): self.assertEqual(self.run_engine(self.engine('exec sleep 60'), input='cancel\n').returncode, 130)
    def test_invalid_netlist(self): self.net.unlink(); self.assertEqual(self.run_engine(self.engine('exit 0')).returncode, 2)
if __name__ == '__main__': unittest.main(verbosity=2)
