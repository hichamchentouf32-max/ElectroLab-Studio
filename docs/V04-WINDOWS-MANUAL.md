# V0.4 — targeted Windows acceptance

Use a separate directory; retain V0.3.1 and existing working dependencies. Unsigned experimental build, not a formal release. Check BUILD.txt and SHA256SUMS.txt. No bundled external binaries.

## Automated gate
Both Linux and Windows integration, CTest, supervisor, real ngspice numerical references, component/schematic/generator tests and staged smoke must pass for the exact package commit. Previous source da052400bfb528649a0dedcffbe9d2b066af43d4 completed integration successfully (run 48747918887); this does not certify a new package commit.

## Two targeted human workflows
1. Open the previously saved 12 V divider .elsch. Select R2 (2 kOhm), use combined workspace, run DC, select output voltage (8 V). Enable Auto-refresh after Apply. Change R2 to 1 kOhm through selected-component value or slider (configure range 1000–3000 ohms if needed). Expect 6 V after run completion, source current -6 mA if selected. Undo should restore the circuit value but requires explicit rerun. Verify 8 V again after rerun. Check workspace switching, visible controls and usable resizing. Do not overwrite the original schematic.
2. Open Help with F1 in the editor, search Troubleshooting, then close Help and verify circuit remains intact. Report only material visual/usability defects. If run status indicates failure, do not interpret retained results as current.

Known limits: refresh only after committed selected-component edits, no full topology auto-refresh, no continuous real-time guarantee, generic semiconductor models, Qucs-S console-only results, trusted inputs only. Full visual acceptance and user approval required before formal release or main merge.
