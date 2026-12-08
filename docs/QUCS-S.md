# Qucs-S feasibility
Reviewed upstream revision 8547af3d71a9071b7a09920b5375397ffda518db (https://github.com/ra3xdh/qucs_s/tree/8547af3d71a9071b7a09920b5375397ffda518db).
README and root CMake confirm Qt6, CMake, schematic capture and ngspice/Xyce support. COPYING contains GPL v2; individual source and dependency terms must be checked before redistribution.
Decision: first evaluate Qucs-S as a separate editor process and exchange trusted SPICE decks, avoiding a premature fork and direct linkage. This is an experimental boundary, not a legal conclusion or a completed editor adaptation.
Acceptance: pinned upstream build, open a native schematic, export netlist, compare its connectivity and numerical output with our reference, then design a reliable editor-to-core integration. No upstream code imported yet.
