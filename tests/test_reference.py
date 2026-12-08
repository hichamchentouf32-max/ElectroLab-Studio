import subprocess, sys, unittest
exe=sys.argv.pop(1)
class Reference(unittest.TestCase):
 def solve(self,net):
  p=subprocess.run([exe],input=net,text=True,capture_output=True,check=True)
  return {k:float(v) for k,v in map(str.split,p.stdout.splitlines())}
 def test_divider(self): self.assertAlmostEqual(self.solve('V1 in 0 12\nR1 in out 1000\nR2 out 0 2000\n')['out'],8)
 def test_current(self): self.assertAlmostEqual(self.solve('I1 0 a 0.002\nR1 a 0 1000\n')['a'],2)
 def test_parallel(self): self.assertAlmostEqual(self.solve('I1 0 a 0.003\nR1 a 0 1000\nR2 a 0 2000\n')['a'],2)
 def test_negative(self): self.assertAlmostEqual(self.solve('V1 a 0 -5\nR1 a 0 10\n')['a'],-5)
 def test_floating(self): self.reject('R1 a b 1000\n')
 def test_zero(self): self.reject('R1 a 0 0\n')
 def test_unsupported(self): self.reject('C1 a 0 1\n')
 def test_duplicate(self): self.reject('R1 a 0 1\nR1 a 0 2\n')
 def test_conflict(self): self.reject('V1 a 0 1\nV2 a 0 2\n')
 def reject(self,net): self.assertNotEqual(subprocess.run([exe],input=net,text=True,capture_output=True).returncode,0)
if __name__=='__main__': unittest.main(verbosity=2)
