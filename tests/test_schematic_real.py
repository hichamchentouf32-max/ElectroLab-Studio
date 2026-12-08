"""Check the actual C++ schematic export through Rust and ngspice."""
import pathlib, subprocess, sys, tempfile
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
def main():
    generator, core = (str(pathlib.Path(p).resolve(strict=True)) for p in sys.argv[1:3])
    engine = sys.argv[3]
    with tempfile.TemporaryDirectory() as tmp:
        folder = pathlib.Path(tmp)
        deck = folder / "divider.cir"
        subprocess.run([generator, str(deck)], check=True, timeout=10)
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
if __name__ == "__main__":
    main()
