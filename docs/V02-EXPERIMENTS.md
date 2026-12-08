# V0.2 real-engine experiment protocol
Status: implemented, execution pending. Run tests/test_spice_real.py with the Rust supervisor executable and separately installed ngspice console executable. Each original deck writes one ASCII plot into a unique temporary directory; parser output is checked against independent analytic equations. No commercial models or external datasets.
- DC: 12 V, 1k/2k divider, expected 8 V, absolute tolerance 1e-6 V.
- AC: R=1k, C=1u, 10 Hz to 10 kHz, 20 points/decade; compare complex response H=1/(1+j*2*pi*f*R*C), magnitude relative error <=1%, phase error <=1 degree at every sample.
- Transient: 5 V step with 1 ns rise, 5 ms run, max step 10 us. Compare to ideal RC exponential, tau from interpolated 63.212% crossing within 2%, maximum absolute waveform error <=50 mV.
- CI on Linux and Windows; no numerical result is claimed until real workflow evidence is recorded. These tests connect Rust to the standalone Python result parser, not yet Qt.
