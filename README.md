# ElectroLab Pro — V0.1.2 integration bootstrap
Native Windows/Linux circuit simulator project. Experimental Qt console -> Rust supervisor -> ngspice. Independent C++ DC reference solver. V0.1 experimental integration milestone validated; not a complete simulator or production release.
Build: cmake -S . -B build -DELECTROLAB_QT=ON; cmake --build build --config Release; ctest --test-dir build -C Release --output-on-failure.
Requires Qt6 Widgets, C++20, Rust/Cargo, Python3 and ngspice. Set ELECTROLAB_NGSPICE to the trusted engine executable if needed. Only trusted netlists: SPICE control commands are not sandboxed. Qucs-S is a separately installed external application; see third-party license notes. See docs/ARCHITECTURE.md.

## License and security
Original ElectroLab source: GPL-3.0-only. See LICENSE, SECURITY.md and docs/THIRD-PARTY-LICENSES.md. External programs are separately installed and retain their own licenses. No bundled binaries are authorized by this notice. V0.1 native Qt schematic import validated on Linux for the reference circuit. Windows native import and desktop acceptance remain pending.

See docs/V01-CLOSURE.md for acceptance evidence and docs/V02-PLAN.md for the next milestone.
