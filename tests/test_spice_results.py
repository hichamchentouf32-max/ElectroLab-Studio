import pathlib
import sys
import tempfile
import unittest
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
from spice_results import parse_ascii, read_raw, ResultError

DC = """Title: divider
Plotname: Operating Point
Flags: real
No. Variables: 2
No. Points: 1
Variables:
 0 v(in) voltage
 1 v(out) voltage
Values:
0 12
 8.000000e+00
"""
AC = """Title: RC
Plotname: AC Analysis
Flags: complex
No. Variables: 2
No. Points: 2
Variables:
 0 frequency frequency
 1 v(out) voltage
Values:
0 1e3,0
 0.5,-0.5
1 2e3,0
 0.2,-0.4
"""
class ResultsTests(unittest.TestCase):
    def test_dc(self):
        r = parse_ascii(DC)
        self.assertEqual(r["schema_version"], 1)
        self.assertEqual(r["analysis"], "dc_op")
        self.assertEqual(r["vectors"][1]["samples"], [8.0])
        self.assertEqual(r["vectors"][1]["unit"], "V")
    def test_ac(self):
        r = parse_ascii(AC)
        self.assertEqual(r["analysis"], "ac")
        self.assertEqual(r["vectors"][1]["samples"], [[.5,-.5],[.2,-.4]])
    def test_transient(self):
        r = parse_ascii(DC.replace("Operating Point","Transient Analysis").replace("v(in) voltage","time time"))
        self.assertEqual(r["analysis"],"transient")
        self.assertEqual(r["vectors"][0]["unit"],"s")
    def test_native_attributes(self):
        raw = DC.replace("Variables:\n", "Variables:\n\n").replace("0 v(in) voltage", "0 v(in) voltage min=0 max=12").replace("Values:", "\nValues:")
        self.assertEqual(parse_ascii(raw)["vectors"][1]["samples"], [8.0])
        with self.assertRaises(ResultError):
            parse_ascii(raw.replace("min=0", "unexpected"))
    def test_crlf(self):
        self.assertEqual(parse_ascii(DC.replace("\n","\r\n"))["point_count"],1)
    def test_rejections(self):
        for bad in ["", DC.replace("No. Points: 1","No. Points: 0"),
                    DC.replace("No. Points: 1","No. Points: 999999999"),
                    DC.replace("8.000000e+00","nan"), DC.replace("8.000000e+00","inf"),
                    DC.replace("8.000000e+00","1e999"), DC.replace("8.000000e+00",""),
                    DC.replace("1 v(out)","1 v(in)"), DC.replace("0 12","1 12"),
                    DC.replace("Values:","Binary:"), DC+DC, DC.replace("Flags: real","Flags: unknown"),
                    AC.replace("0.5,-0.5","0.5"), DC.replace("Plotname: Operating Point","Plotname: Noise"),
                    DC.replace("Flags: real","Flags: real\nFlags: real")]:
            with self.subTest(bad=bad), self.assertRaises(ResultError):
                parse_ascii(bad)
    def test_file(self):
        with tempfile.TemporaryDirectory() as d:
            p = pathlib.Path(d)/"a.raw"
            p.write_bytes(DC.encode("ascii"))
            self.assertEqual(read_raw(p)["point_count"],1)
            p.write_bytes(b"\xff")
            with self.assertRaises(ResultError): read_raw(p)
if __name__ == "__main__":
    unittest.main()
