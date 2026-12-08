"""Bounded parser for ngspice ASCII rawfile, one plot per input (schema v1)."""
import argparse
import json
import math
import re
from pathlib import Path

MAX_BYTES = 32 * 1024 * 1024
MAX_VALUES = 1_000_000
MAX_VECTORS = 256
NUMBER = re.compile(r"[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?\Z")
UNITS = {"voltage": "V", "current": "A", "time": "s", "frequency": "Hz", "temperature": "degC"}
ANALYSES = {"operating point": "dc_op", "dc transfer characteristic": "dc_sweep",
            "ac analysis": "ac", "transient analysis": "transient"}

class ResultError(ValueError):
    pass

def number(token):
    if not NUMBER.fullmatch(token):
        raise ResultError("invalid numeric token")
    value = float(token)
    if not math.isfinite(value):
        raise ResultError("nonfinite value")
    return value

def parse_ascii(text):
    if len(text) > MAX_BYTES:
        raise ResultError("input exceeds limit")
    lines = iter(text.splitlines())
    header = {}
    for line in lines:
        if line.strip() == "Variables:":
            break
        key, sep, value = line.partition(":")
        if not sep or not key.strip() or key.strip() in header:
            raise ResultError("invalid or duplicate header")
        header[key.strip()] = value.strip()
    else:
        raise ResultError("missing Variables section")
    try:
        analysis = ANALYSES[header["Plotname"].lower()]
        flags = header["Flags"].split()
        if flags not in (["real"], ["complex"]):
            raise ResultError("unsupported flags")
        complex_data = flags == ["complex"]
        nv, np = (int(header[k]) for k in ("No. Variables", "No. Points"))
    except (KeyError, ValueError) as exc:
        raise ResultError("unsupported or malformed header") from exc
    if not (1 <= nv <= MAX_VECTORS and 1 <= np and nv * np <= MAX_VALUES):
        raise ResultError("invalid or excessive dimensions")
    vectors = []
    names = set()
    for i in range(nv):
        fields = next((line.split() for line in lines if line.strip()), [])
        if len(fields) < 3 or fields[0] != str(i) or fields[1].lower() in names:
            raise ResultError(f"invalid variable declaration at index {i}: {fields!r}")
        for attribute in fields[3:]:
            if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*=[^\\s=]+", attribute):
                raise ResultError(f"unsupported variable attribute: {attribute!r}")
        names.add(fields[1].lower())
        vectors.append({"name": fields[1], "kind": fields[2],
                        "unit": UNITS.get(fields[2].lower()), "samples": []})
    if next((line.strip() for line in lines if line.strip()), "") != "Values:":
        raise ResultError("missing ASCII Values section")
    values = (line.split() for line in lines if line.strip())
    for point in range(np):
        for i, vector in enumerate(vectors):
            fields = next(values, [])
            if i == 0:
                if len(fields) != 2 or fields[0] != str(point):
                    raise ResultError("missing or out-of-order point")
                token = fields[1]
            else:
                if len(fields) != 1:
                    raise ResultError("truncated or malformed point")
                token = fields[0]
            if complex_data:
                parts = token.split(",")
                if len(parts) != 2:
                    raise ResultError("invalid complex value")
                sample = [number(p) for p in parts]
            else:
                sample = number(token)
            vector["samples"].append(sample)
    if next(values, None) is not None:
        raise ResultError("unexpected trailing data or multiple plots")
    return {"schema_version": 1, "analysis": analysis,
            "representation": "complex_pair" if complex_data else "real",
            "point_count": np, "vectors": vectors, "diagnostics": []}

def read_raw(path):
    with Path(path).open("rb") as stream:
        data = stream.read(MAX_BYTES + 1)
    if len(data) > MAX_BYTES:
        raise ResultError("input exceeds limit")
    try:
        return parse_ascii(data.decode("ascii"))
    except UnicodeDecodeError as exc:
        raise ResultError("not an ASCII rawfile") from exc

def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("rawfile")
    args = cli.parse_args()
    try:
        print(json.dumps(read_raw(args.rawfile), allow_nan=False, separators=(",", ":")))
    except (OSError, ResultError) as exc:
        cli.exit(2, f"Result rejected: {exc}\n")

if __name__ == "__main__":
    main()
