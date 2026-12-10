# V0.3 Windows manual evidence — 2026-12-10
Tested package commit 4e887075b1b88259a087268099a2238e565439d4, workflow 48169750821. User screenshots and confirmations; screenshots not published.

- DC reference: input 12 V, output 8 V; reference selector lacks current, generated divider exposes source current -4 mA.
- AC reference: 61 points, 10 Hz magnitude 0.998031905 V, -0.0171115043 dB, phase -3.59527378 deg.
- Transient reference: 527 points, final 4.9663116 V.
- Native divider: 12 V / 1 kOhm / 2 kOhm, output 8 V and source -4 mA. Save/reopen, rotation, edit, undo/redo, restart confirmed.
- Diode 0.574479458 V; LED 2.08035684 V; Zener 5.09949184 V; NPN collector 567.034686 uA, base 5.67034317 uA; NMOS gate 0 A, drain approximately 2 mA.
- Sine 1 kHz, 2 V peak, RMS 1.4142089 V; square RMS 1.9986662 V; triangle RMS 1.1547005 V; offset 5 V sine total RMS 5.1961512 V.
- Dual V/A channels: 180 deg equivalent phase; native transient divider shared V axes: 0 deg, output DC 0.66666667 V, AC RMS 0.94280594 V. Original DC schematic unchanged.
- Zoom/pan/cursor/reset confirmed by user. Qucs-S console input 12 V output 8 V. Invalid JSON preserved previous curve (user confirmation); message not confirmed. Recovery simulation succeeded. Stop confirmed by user; subsequent sine simulation succeeded. No process-tree verification.

## Defects and pending checks
Plot overlaps labels/cursor and clips; generator inaccessible at smaller window; schematic labels lack units and overlap wires; current scale inappropriate for single-point measurements; JSON error message not confirmed. PNP/PMOS and custom duty have automated numerical coverage, no manual GUI evidence. Remaining GUI checks and corrections required before release. No full redesign or V0.4 authorization assumed.
