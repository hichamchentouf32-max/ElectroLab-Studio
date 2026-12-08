"""Compare real ngspice ASCII rawfile results with independent analytic RC/DC oracles."""
import math
import pathlib
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from spice_results import read_raw

def require(ok, message):
    if not ok:
        raise AssertionError(message)

def run(core, engine, case):
    with tempfile.TemporaryDirectory() as tmp:
        folder = pathlib.Path(tmp)
        deck = folder / "input.cir"
        shutil.copyfile(ROOT / "examples" / ("v02_" + case + ".cir"), deck)
        p = subprocess.run([core, engine, str(deck)], cwd=folder,
                           capture_output=True, text=True, timeout=40)
        require(p.returncode == 0, p.stdout + p.stderr)
        raw = folder / "result.raw"
        try:
            return read_raw(raw)
        except ValueError:
            with raw.open("rb") as stream:
                print("Rawfile diagnostic prefix:", repr(stream.read(4096)), flush=True)
            raise

def vector(result, name):
    found = [v["samples"] for v in result["vectors"] if v["name"].lower() == name]
    require(len(found) == 1, "missing vector: " + name)
    return found[0]

def main():
    core = str(pathlib.Path(sys.argv[1]).resolve(strict=True))
    engine = shutil.which(sys.argv[2])
    require(engine is not None, "ngspice unavailable")
    engine = str(pathlib.Path(engine).resolve(strict=True))
    dc = run(core, engine, "dc")
    require(dc["analysis"] == "dc_op" and dc["point_count"] == 1, "DC plot")
    err = abs(vector(dc, "v(out)")[0] - 8.0)
    require(err <= 1e-6, f"DC error: {err}")
    print(f"DC: absolute voltage error {err:.9g} V")
    ac = run(core, engine, "ac")
    require(ac["analysis"] == "ac" and ac["point_count"] >= 60, "AC plot")
    freqs = vector(ac, "frequency")
    values = vector(ac, "v(out)")
    require(all(b[0] > a[0] for a,b in zip(freqs,freqs[1:])), "frequency order")
    require(abs(freqs[0][0]-10)<1e-6 and abs(freqs[-1][0]-10000)<.01, "frequency coverage")
    mag_error = phase_error = 0.0
    for f, pair in zip(freqs, values):
        expected = 1 / (1 + 2j * math.pi * f[0] * .001)
        actual = complex(*pair)
        mag_error = max(mag_error, abs(abs(actual)/abs(expected)-1))
        phase_error = max(phase_error, abs(math.degrees(math.atan2(actual.imag,actual.real)-math.atan2(expected.imag,expected.real))))
    require(mag_error <= .01 and phase_error <= 1, f"AC errors: {mag_error}, {phase_error}")
    print(f"AC: {len(values)} samples; max relative magnitude error {mag_error:.9g}; max phase error {phase_error:.9g} deg")
    tran = run(core, engine, "tran")
    require(tran["analysis"] == "transient", "transient plot")
    times, volts = vector(tran, "time"), vector(tran, "v(out)")
    require(len(times) >= 500 and times[0] == 0 and times[-1] >= .004999, "transient coverage")
    require(all(b>a for a,b in zip(times,times[1:])), "time order")
    target = 5 * (1-math.exp(-1))
    crossing = next((i for i in range(1,len(volts)) if volts[i-1] < target <= volts[i]), None)
    require(crossing is not None, "RC crossing missing")
    i = crossing
    tau = times[i-1] + (target-volts[i-1])*(times[i]-times[i-1])/(volts[i]-volts[i-1])
    tau_error = abs(tau/.001-1)
    max_error = max(abs(v-5*(1-math.exp(-t/.001))) for t,v in zip(times,volts))
    require(tau_error <= .02 and max_error <= .05, f"transient errors: {tau_error}, {max_error}")
    print(f"Transient: {len(times)} samples; tau={tau:.9g} s; relative error={tau_error:.9g}; max waveform error={max_error:.9g} V")

if __name__ == "__main__":
    main()
