"""Check the actual C++ schematic export through Rust and ngspice."""
import math, pathlib, subprocess, sys, tempfile
from test_components_real import read_raw, vector, require, run as run_checked
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
def main():
    generator, core = (str(pathlib.Path(p).resolve(strict=True)) for p in sys.argv[1:3])
    engine = sys.argv[3]
    with tempfile.TemporaryDirectory() as tmp:
        folder = pathlib.Path(tmp)
        deck = folder / "divider.cir"
        subprocess.run([generator, str(deck), str(folder/"sine_divider.cir"), str(folder/"rc_filter.cir"), str(folder/"rc_ac.cir")], check=True, timeout=10)
        run = subprocess.run([core, engine, str(deck)], cwd=folder, capture_output=True, text=True, timeout=30)
        if run.returncode:
            raise RuntimeError(run.stdout + run.stderr)
        raw = folder / "result.raw"
        if not raw.exists():
            raise RuntimeError("No rawfile: " + run.stdout + run.stderr)
        # Independent expected divider output, parse ASCII raw file by variable order.
        content = raw.read_text()
        import re
        names = re.findall(r"^\s*\d+\s+(\S+)\s+(?:voltage|current)\s*$", content.split("Values:")[0], re.M | re.I)
        values = content.split("Values:", 1)[1].split()
        if values[0] != "0" or len(values) != len(names)+1:
            raise RuntimeError("Unexpected raw format")
        observed = dict(zip((n.lower() for n in names), map(float, values[1:])))
        if abs(observed["v(n4)"] - 8) > 1e-6 or abs(observed["v(n1)"] - 12) > 1e-6:
            raise RuntimeError(str(observed))
        print("Generated schematic DC divider passed:", observed)
        for case in ("sine_divider","rc_filter"):
            target=folder/case
            target.mkdir()
            run_checked([core, engine, str(folder/(case+".cir"))],target)
            result=read_raw(target/"result.raw")
            require(result["analysis"]=="transient",case+" analysis")
            ts=vector(result,"time")
            vin=vector(result,"v(n1)")
            vout=vector(result,"v(n4)")
            require(len(ts)>=4750 and len(ts)==len(vin)==len(vout),case+" samples")
            require(0<=ts[0]<=1e-6 and abs(ts[-1]-.005)<1e-9,case+" duration")
            require(all(0<b-a<=1.001e-6 for a,b in zip(ts,ts[1:])),case+" time ordering")
            omega=2*math.pi*1000
            dc=1 if case=="sine_divider" else 0
            ein=max(abs(v-dc-2*math.sin(omega*t)) for t,v in zip(ts,vin))
            require(ein<1e-7,case+" input waveform")
            if case=="sine_divider":
                reference=[(1+2*math.sin(omega*t))*2/3 for t in ts]
            else:
                # Solution of tau*y'+y=2*sin(w*t), y(0)=0.
                k=omega*.001
                reference=[2/(1+k*k)*(math.sin(omega*t)-k*math.cos(omega*t)+k*math.exp(-t/.001)) for t in ts]
            error=max(abs(v-ref) for v,ref in zip(vout,reference))
            require(error< (1e-7 if case=="sine_divider" else 2e-4),f"{case} output error {error}")
            print(f"Generated schematic {case}: {len(ts)} samples; max input error {ein:.12g} V; max output error {error:.12g} V",flush=True)
        target=folder/"rc_ac"
        target.mkdir()
        run_checked([core,engine,str(folder/"rc_ac.cir")],target)
        result=read_raw(target/"result.raw")
        require(result["representation"]=="complex_pair","AC complex data")
        frequencies=[complex(*x).real for x in vector(result,"frequency")]
        vin=[complex(*x) for x in vector(result,"v(n1)")]
        vout=[complex(*x) for x in vector(result,"v(n4)")]
        require(len(frequencies)==len(vin)==len(vout) and len(frequencies)>=200,"AC sample count")
        require(abs(frequencies[0]-10)<1e-6 and abs(frequencies[-1]-100000)<.1,"AC frequency coverage")
        require(all(b>a for a,b in zip(frequencies,frequencies[1:])),"AC frequency ordering")
        import cmath
        magnitude_error=phase_error=0.
        for f,vi,vo in zip(frequencies,vin,vout):
            require(abs(vi-1)<1e-7,"AC source amplitude/phase")
            expected=1/(1+1j*2*math.pi*f*.001)
            actual=vo/vi
            magnitude_error=max(magnitude_error,abs(abs(actual)/abs(expected)-1))
            phase_error=max(phase_error,abs(math.degrees(cmath.phase(actual/expected))))
        require(magnitude_error<=.01,f"AC magnitude relative error {magnitude_error}")
        require(phase_error<=1,f"AC phase error {phase_error} degrees")
        print(f"Native RC AC: {len(frequencies)} points; max relative magnitude error {magnitude_error:.12g}; max phase error {phase_error:.12g} deg",flush=True)
if __name__ == "__main__":
    main()
