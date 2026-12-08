# Third-party license boundary — V0.1
The original ElectroLab source is GPL-3.0-only (see LICENSE). This does not relicense third-party code.

- Qt 6 Widgets: used as linked library; comply with applicable Qt GPLv3/LGPLv3 terms and third-party notices. https://doc.qt.io/qt-6/licensing.html
- Qucs-S: pinned upstream revision 8547af3d71a9071b7a09920b5375397ffda518db, COPYING GPLv2 text. Invoked as an external executable via a documented file/CLI boundary. No upstream source copied into this repository. No conclusion that a future combined work is compatible; review before any fork, direct code reuse, linkage or bundled distribution. https://github.com/ra3xdh/qucs_s/tree/8547af3d71a9071b7a09920b5375397ffda518db
- ngspice: external executable, separately installed; upstream notices and bundled components require review before redistribution. https://ngspice.sourceforge.io/
- Rust/Cargo, Python, CMake and compiler toolchains: development/runtime tooling; their own terms remain applicable. Cargo manifest has no external crate dependencies at this revision.
- GitHub Actions: external workflow dependencies retain their own license terms.

Scope: source-only repository publication, not permission to distribute compiled Qt/Qucs-S/ngspice packages. Before shipping binaries, inventory exact versions and dependencies, preserve notices, review corresponding-source and relinking obligations as applicable. No proprietary simulator code or models are intended to be distributed.

## V0.2 source-only inventory update
Original component catalog and test circuits created in-repository; Qt Widgets/Core, Python standard library, C++ standard library and Rust standard library remain the primary dependencies. Windows native Qucs feasibility uses separately installed UCRT64 toolchain and Qt packages, logs pacman package versions, builds pinned upstream from source; no bundled distribution or license clearance claimed. GitHub Actions and compiler dependencies are build infrastructure, not proof of redistribution eligibility. Qt 6.8.3 MSVC is used by the existing Windows integration. Full transitive license and binary distribution audit remains required before shipping installers.
