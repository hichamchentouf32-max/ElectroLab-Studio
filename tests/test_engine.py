import pathlib, re, subprocess, sys
core, engine, netlist = sys.argv[1:]
result = subprocess.run([core, engine, str(pathlib.Path(netlist).resolve())], capture_output=True, text=True, timeout=40)
assert result.returncode == 0, result.stderr + result.stdout
m = re.search(r'^\s*v\(out\)\s*=\s*([+-]?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)\s*$', result.stdout, re.M)
assert m, result.stdout
assert abs(float(m.group(1))-8.0) < 1e-6, result.stdout
bad = subprocess.run([core, str(pathlib.Path(netlist).resolve())+'.missing-engine', netlist], capture_output=True, text=True, timeout=20)
assert bad.returncode != 0
print('ngspice divider and missing-engine checks passed')
