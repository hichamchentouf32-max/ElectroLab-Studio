"""Export trusted Qucs-S schematics using the pinned upstream CLI."""
import argparse
import pathlib
import subprocess
import tempfile
import os

def export(editor, schematic, output):
    editor = pathlib.Path(editor).resolve(strict=True)
    schematic = pathlib.Path(schematic).resolve(strict=True)
    output = pathlib.Path(output).resolve()
    if schematic.suffix.lower() != ".sch" or output.suffix.lower() not in {".cir", ".sp", ".ckt"}:
        raise ValueError("Expected .sch input and SPICE output")
    if output.exists():
        raise FileExistsError(output)
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        deck = pathlib.Path(tmp) / "export.cir"
        result = subprocess.run([str(editor), "-n", "--ngspice", "-i", str(schematic), "-o", str(deck)], cwd=schematic.parent, capture_output=True, text=True, errors="replace", timeout=60)
        if result.returncode != 0 or not deck.is_file() or not deck.stat().st_size:
            raise RuntimeError(f"Qucs-S export failed: {result.returncode} {result.stderr}")
        # Exclusive creation prevents overwriting existing work.
        with output.open("xb") as target:
            target.write(deck.read_bytes())
    return output

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("editor")
    p.add_argument("schematic")
    p.add_argument("output")
    a = p.parse_args()
    print(export(a.editor, a.schematic, a.output))
