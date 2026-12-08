# Windows manual desktop acceptance (V0.2)

Status: NOT EXECUTED. Record tester, date, Windows build, exact source SHA, Qt/ngspice/Qucs/Python versions, screenshots or notes and PASS/FAIL for each item. Offscreen CI cannot substitute for this checklist. Use trusted repository fixtures only.

## Setup
Use the existing README build instructions with Qt6 Widgets, C++20, Rust, Python, ngspice and separately installed Qucs-S. Set ELECTROLAB_NGSPICE, ELECTROLAB_PYTHON and ELECTROLAB_QUCS to valid local executable paths as appropriate. Build the intended develop revision. Do not run an untrusted executable or netlist.

| ID | Manual action | Expected behavior |
|---|---|---|
| M01 | Start application; resize/maximize | Controls usable; no clipped critical information or crash |
| M02 | Run structured examples/v02_meter_dc.cir | 8 V mean/RMS, -4 mA source mean, 4 mA RMS |
| M03 | Run structured examples/v02_meter_sine.cir | 1.41421 V RMS approximately, 1 kHz, 4 Vpp approximately |
| M04 | Run structured examples/v02_ac.cir; change magnitude/phase | Frequency log scale; mode labels and cursor update |
| M05 | Zoom, pan, reset and change cursor | Stable plot; correct units, no stale cursor readout |
| M06 | Create new .elproj next to a copied trusted circuit, reopen and run | Correct name/path/mode, successful result |
| M07 | Open malformed .elproj | Clear failure status, previous valid project retained |
| M08 | Open invalid JSON after valid result | Clear failure status, previous valid plot retained |
| M09 | Open component catalog; enter invalid passive value and node | Copy disabled; valid input restores preview |
| M10 | Run examples/qucs_divider.sch | Native export and original schematic output 8 V |
| M11 | Stop an active trusted simulation or export | Cancelled status; subsequent valid run succeeds |
| M12 | Close during a trusted active run; relaunch | No persistent direct child from the run; application starts normally |

M11/M12 require a controlled trusted long-running fixture and observation of process state; do not claim pass if operation finishes before cancellation. Native UI, DPI and responsiveness are manual acceptance, not inferred from CI. No real hardware or commercial accuracy claim.
