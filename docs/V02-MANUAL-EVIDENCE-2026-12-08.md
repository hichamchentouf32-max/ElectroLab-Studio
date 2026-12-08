# V0.2 — Windows desktop evidence, 2026-12-08
Tested package source 1c241d08aee8da438682adf4694e756bdd166e91, Actions artifact 16158964967, run 48042374495. Operator supplied screenshots and observations in conversation; screenshots not published for privacy. Windows 11 build 26100.9711, Python 3.13.6, Qt 6.8.3 MSVC x64, ngspice 47, Qucs-S 26.2.0 installer reported.
- Startup, maximize, DC 8 V, current -4 mA / RMS 4 mA.
- Sine 4008 samples, RMS 1.4142089 V, 1000 Hz, 3.9999938 Vpp.
- Zoom/pan/cursor: sample 769, 0.00076228 s, -1.99404967 V.
- AC 61 samples, 10 Hz magnitude 0.998031905 V, -0.0171115043 dB re 1 V, phase -3.59527378 degrees.
- RC 527 points, 5 ms, final 4.9663116 V; identical displayed values on project reopen and restart.
- Catalog: 2200 ohm accepted, negative resistance rejected and copy disabled, 1 uF accepted.
- Native Qucs divider: 12 V input, 8 V output.
- Invalid JSON rejected; valid prior plot retained on repeated test; new RC simulation succeeds without Stop. Initial reported need for Stop not reproduced (BUG-001 observation).
- Cancellation: operator stopped trusted RC long transient; UI reported failed or stopped; subsequent sine run passed. 
- Close during active run reported by operator; subsequent tasklist filter electrolab/ngspice returned no matches. This is a point-in-time observation, not proof of general process-tree containment. Relaunch specifically after this final close not confirmed.
14 conversational checks satisfactory with caveats above; not equivalent to every item of original checklist. Invalid project rejection and invalid node/recovery not independently demonstrated manually; automated coverage remains. No installer release or general accuracy claim.
Native Windows run 48039991087 and Linux run 48039991124 completed successfully, as verified via GitHub jobs. User authorized progression to V0.3. Preserve tested SHA; no main merge or binary distribution clearance.
