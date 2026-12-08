# V0.2 acceptance record — 2026-12-08

## Disposition: NOT CLOSED
Evidence baseline: a7c15bd712979bad65c3c4a8aa764fd06342f26e.
No merge, release, installer distribution or V0.3 implementation authorized by this report.

## Verified automated evidence
- Integration run [48039990842](https://github.com/hichamchentouf32-max/ElectroLab-Studio/actions/runs/48039990842), Windows job 147386483125 and Linux job 147386483637: both completed success, 9/9 CTest on each OS.
- Reference run [48039990960](https://github.com/hichamchentouf32-max/ElectroLab-Studio/actions/runs/48039990960): both OS jobs succeeded.
- Native Qucs Linux prior code baseline a31b787b28359329a7ca767c49229e90775ea593: [48036883897](https://github.com/hichamchentouf32-max/ElectroLab-Studio/actions/runs/48036883897) succeeded.
- Current native Linux [48039991124](https://github.com/hichamchentouf32-max/ElectroLab-Studio/actions/runs/48039991124) and native Windows [48039991087](https://github.com/hichamchentouf32-max/ElectroLab-Studio/actions/runs/48039991087): compiling at inspection; not accepted.

## Observed numerical results (Windows and Linux)
| Metric | Both platforms | Acceptance |
|---|---|---|
| DC output | 8 V | 1e-6 V tolerance |
| DC source current | -0.004 A | 1e-9 A tolerance |
| RC AC | 61 points; max relative magnitude error 4.4408921e-16; phase error 1.90833281e-14 deg | 1% magnitude, 1 deg |
| RC transient | 527 points; tau 0.00100000131 s; relative error 1.31156775e-6; waveform error 1.42950204e-5 V | 2% tau, 0.05 V waveform |
| Sine voltage RMS | 1.4142089098 V | 0.1% of amplitude |
| Sine current RMS | 0.0014142089098 A | 0.1% of amplitude |
| Sine frequency | 1000 Hz | 1 Hz |
| Sine voltage peak-to-peak | 3.99999380979 V | 0.2% of amplitude |
| Generated DC current-source output | 0 V observed absolute error | 1e-8 V |
| Generated RC waveform | 1.49125395588e-7 V maximum error | 0.2% full scale |
| Generated RL waveform | 1.49125941457e-9 A maximum error | 0.2% full scale |

These are analytical ideal-circuit benchmarks, not general error bounds or commercial-simulator comparisons. Mean sine values differ at floating-point residual level (Windows 1.71144210173e-12 V, Linux 4.40227047373e-12 V). Source current sign follows SPICE convention. No hardware measurement claims.

## Outstanding gates
1. Native Windows Qucs source build, export and original schematic execution.
2. Current Linux native Qucs regression.
3. Manual Windows desktop acceptance per checklist.
4. Review residual risks and source-only scope before seeking user approval to close. Binary redistribution and installer license review remain separate gates.
5. Record exact tested source commit; no release on docs-only evidence alone.

## Residual risks
Trusted input only; SPICE commands and native schematic import not sandboxed. Direct child cancellation, not process-tree containment. Bounded retained GUI log and parser input; not OS memory or disk quotas. Project manifests reference existing circuits and do not package dependencies. Current instrument display is single-vector, frequency is estimated from repeated midrange crossings, and AC dB is relative to unit amplitude rather than general transfer ratio. No complete native schematic editor. No Multisim superiority claim.
