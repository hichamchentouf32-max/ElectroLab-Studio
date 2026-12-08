# V0.1 experimental acceptance — 2026-12-08

Decision: PASS for the experimental integration milestone, with explicit scope limits. Not a production release or binary distribution approval.

Validated source commit: f9e581795ba4ccbf450fd6f8a979886489c5583c.

## Evidence
- Reference workflow 48012527538: Windows and Linux passed on the earlier source snapshot; reference CTest also passed in both jobs of the current integration run.
- Integration workflow 48013754248: Windows and Linux passed compilation, Rust supervisor tests, CTest, actual ngspice divider and Qt-to-Rust-to-ngspice test.
- Native workflow 48013754172, job 147297807833: pinned Qucs-S compilation, native export, independent primitive connectivity and numerical check, Qt build, Qt native export verification, original unmodified schematic simulation through Qt/Rust/ngspice all passed on Ubuntu.
- Original Qucs-S print output retrieved by Qt: v(out) = 8.000000e+00; theoretical divider voltage 8 V. Agreement at tested precision only.
- Original source licensed GPL-3.0-only; external tools kept separate. Third-party license boundary documented, not a complete binary distribution clearance.

## Limitations carried forward
- Native Qucs-S import validated on Linux only; Windows native export and interactive Windows 11 acceptance remain untested.
- Scope: trusted circuits only. No sandbox; arbitrary SPICE commands can execute with process permissions. Per-run directories do not provide a security boundary.
- Supervisor cancellation covers direct child, not arbitrary descendants. Qt shutdown fallback can leave an engine orphan in exceptional cases.
- Native result reading currently handles bounded text print files, not general structured waveform data. No full AC/transient acceptance, integrated schematic editor, commercial component library, or instrument suite.
- No packaged third-party binaries; exact dependency inventory, notices, redistribution obligations and license compatibility required before any binary release.
- Public repository settings, branch protection and commit-email privacy require owner review.

## Disposition
Experimental V0.1 closed at the cited source commit; retain develop and prepare V0.2. No merge to main, tag or published release is implied. Documentation-only closure does not change the tested code.
