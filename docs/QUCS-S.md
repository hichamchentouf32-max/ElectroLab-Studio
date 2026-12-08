# Qucs-S feasibility
Reviewed upstream revision 8547af3d71a9071b7a09920b5375397ffda518db (https://github.com/ra3xdh/qucs_s/tree/8547af3d71a9071b7a09920b5375397ffda518db).
README and root CMake confirm Qt6, CMake, schematic capture and ngspice/Xyce support. COPYING contains GPL v2; individual source and dependency terms must be checked before redistribution.
Decision: first evaluate Qucs-S as a separate editor process and exchange trusted SPICE decks, avoiding a premature fork and direct linkage. This is an experimental boundary, not a legal conclusion or a completed editor adaptation.
Acceptance: pinned upstream build, open a native schematic, export netlist, compare its connectivity and numerical output with our reference, then design a reliable editor-to-core integration. No upstream code imported yet.

## Public repository acceptance status — 2026-12-08
Reference checks passed on Windows and Linux (run 48012527538). Initial Qt build failed because the new start lambda attempted to copy QApplication. Fixed in a7915065ed0d42c43a70063246bae749183dce1f; full Rust/Qt/ngspice integration workflow 48012918601 passed on both operating systems. Pinned upstream Qucs-S build and GUI native schematic export/numerical validation run 48012918646 remain pending. Do not mark V0.1 released or merge to main before this gate and final review. The native import check currently validates export via Qt followed by numerical verification using the exported deck, not every schematic feature or full interactive desktop acceptance. Trusted circuit files only; no sandbox.

## Final experimental acceptance
Run 48013754172 passed all stages, including actual original schematic simulation through Qt/Rust/ngspice and recovery of the native print output v(out) = 8.000000e+00 on Linux. Supersedes pending status above. Windows native import remains unvalidated. See V01-CLOSURE.md.
