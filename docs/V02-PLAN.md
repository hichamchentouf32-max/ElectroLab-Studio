# V0.2 — simulation workspace and numerical results

Status: automated reference, integration, instrument, project, catalog and robustness tests passed both OSes at a7c15bd712979bad65c3c4a8aa764fd06342f26e. Native Qucs gates and manual Windows acceptance remain open; see V02-ACCEPTANCE.md.
Goal: turn the integration console into a practical early simulation workspace for trusted circuits; not Multisim feature parity.

## Architecture
Qt6/C++ workspace and plots; Rust process supervisor; ngspice external batch engine; Qucs-S external schematic import; C++ independent DC oracle and Python scientific test harness. Maintain separate executable boundary and GPL-3.0-only original code. Windows 11 x64 primary, Linux CI secondary. No mandatory MATLAB dependency or paid tools.

## Ordered work packages and acceptance
1. V02-A structured results: versioned result model (analysis, vectors, units, samples, diagnostics); parse ngspice output deterministically, distinguish malformed/nonfinite/truncated data, handle empty data. Unit and cross-platform fixtures. Do not infer success from process exit alone.
2. V02-B DC/AC/transient: actual ngspice fixtures for divider, RC low-pass and RC step. DC 8 V within 1e-6 V; AC analytic magnitude/phase at defined frequencies within 1% magnitude and 1 degree; transient RC time constant within 2% at adequate sample resolution. Record tolerances and actual solver settings. Negative cases and regression on both OSes.
3. V02-C Qt workspace: project explorer, circuit selection, analysis controls, status and diagnostics, interactive zoomable plot, units and axis labels. Headless smoke plus user Windows desktop acceptance; no claims of complete schematic capture.
4. V02-D projects: versioned project file, relative paths, open/save/reopen, atomic saves, schema validation, reject traversal outside project on import, test failure recovery. Trusted inputs only.
5. V02-E component catalog and first instruments: original passive R/L/C and independent sources, model metadata and units; simulated voltmeter, ammeter, oscilloscope and AC/Bode plotter; each tested against known analytical fixtures. No proprietary model copying or hardware bandwidth claims.
6. V02-F integration and safety: Windows native Qucs-S import test, process lifecycle/cancellation review, bounded results, dependency inventory, license review, source-only CI; assess future isolation and document residual risks.

## Exit gates
All work packages implemented and evidenced; both OS integration and reference CI green; DC, AC and transient numerical tolerances met; project roundtrip and malformed input tests green; Qt smoke and manual Windows acceptance recorded. No release/merge before review. Do not weaken tests to obtain green status.

## Future scope
Full schematic editing, extensive validated device library, 30 virtual instruments, Xyce integration, commercial benchmarks, mixed-signal/embedded/PCB features are later milestones, not V0.2 acceptance requirements.
