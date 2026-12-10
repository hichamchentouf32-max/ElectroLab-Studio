# V0.4 — professional workspace proposal
Scope: public normal development only. Strategic AI and confidential research remain private; no book PDFs or confidential research in public repository.
1. Workspace shell: menu, compact toolbar, dockable library and properties, central schematic workspace and results, collapsible console. Preserve existing simulation paths.
2. Plot workspace: readable axes, engineering units with boundary rounding, two-channel controls, zoom/pan/cursor, responsive layouts. Preserve full precision.
3. Editor usability: selection, drag/move, rotation shortcuts, zoom and pan, explicit electrical connections, undo/redo. Maintain existing .elsch compatibility.
4. Designators: separate immutable internal IDs from editable unique per-family labels; deterministic migration, safe netlist naming and tests for save/load, rename and connectivity. No silent renumbering of existing circuits.
5. Regression gates: existing numerical and integration tests, geometry tests at varied sizes and scaling, file compatibility, error recovery. Package only after Windows and Linux gates pass.
Human acceptance limited to significant workflow and visual changes. No formal release or main merge without approval. Advanced AI, symbolic solver and hardware cosimulation are separate research tracks, not prerequisites for V0.4.
