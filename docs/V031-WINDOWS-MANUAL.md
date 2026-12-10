# V0.3.1 — targeted Windows acceptance
Install in a separate directory; retain V0.3 and existing external dependencies. Experimental unsigned package, not a release.
Automated gate: complete Linux and Windows integration, numerical tests, offscreen result geometry and schematic labels, staged smoke test. Linux run 48658031162 at source commit aa4807f70196dd6e770fd40df106f7f5ae30910b: 14/14 CTest plus numerical integration passed, including PNP, PMOS and custom square duty. Do not infer Windows success from Linux.

## Human acceptance (short)
1. Start the application at ordinary Windows display scaling and normal laptop resolution. Verify V0.3.1 title, generator accessible, scrolling possible and no clipped controls.
2. Run the 1 kHz sine generator, 2 V peak, offset 5 V, 5 cycles. Select voltage and current with independent axes. Check labels, plot, cursor, meter and timing stay separate when resizing/maximizing; verify frequency and RMS are consistent with V0.3.
3. Reopen the existing 12 V divider .elsch. Verify units (1 kΩ, 2 kΩ, 12 V), readable labels, unchanged wires and DC output 8 V / source -4 mA. No need to recreate the circuit.
4. Open an invalid JSON with a valid plot loaded. Verify a visible warning and preservation of plot.
5. Report any remaining label/wire collisions, unreadable scales or DPI issues. Do not approve release if material defects remain.

Existing automated tests cover numerical complementary cases; they do not establish all GUI interactions, all display configurations or physical component accuracy. Qucs-S console-only output remains a known limitation. No main merge, formal release or V0.4 until user approval.
