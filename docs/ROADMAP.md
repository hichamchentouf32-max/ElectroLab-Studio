# ElectroLab Studio — approved development direction

## V0.4 closure
Original visual identity, responsive workspace, instrument integration, interactive parameter edits, local searchable Help and contextual F1. Validate Linux/Windows, numerical regressions, cancellation, repeated runs, layout and data compatibility. Targeted user visual acceptance only; no main merge or official release without approval.

## V0.5 — extensible catalog and mixed simulation
Decouple model identifiers, symbols, terminal definitions, typed parameters and engine-specific mappings from UI. Preserve old .elsch migration. Start with tested native analog and digital primitives, then trusted manufacturer SPICE imports with provenance, license and compatibility records. Do not count untested models as supported. Evaluate actual ngspice XSPICE build capabilities, logic levels, event timing, analog/digital bridges, and a logic analyzer. No silent approximation of unsupported devices.

## V0.6 and future research
Expand validated component models, numerical benchmarks, reproducible reports, parameter sweeps and independent-engine comparison. Semiconductor Studio is a proposed isolated module: verify actual CIDER availability and licensing, validate 1D PN junction against analytical approximations, study convergence and mesh sensitivity before 2D/BJT/MOSFET work. No claim of physical semiconductor capability until validated. Keep speculative research, AI strategy and copyrighted source material private. Future embedded co-simulation, fault injection, symbolic analysis and AI assistance require separate requirements and gates.

## Cross-cutting requirements
Stable versioned data contracts, explicit units, reproducibility, bounded resource use, graceful failure, trusted inputs only until isolation exists, dependency inventory, license checks and original UI assets. Help evolves with supported features: English initial local guide, planned Spanish and French, contextual component references, theory, tutorials, troubleshooting and credits. Distinguish planned from shipped capabilities. No bundled third-party binaries until distribution review. No performance superiority claims without comparable measurements.
