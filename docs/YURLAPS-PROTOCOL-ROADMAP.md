# YurLaps roadmap

Done:
- YLP-1 frame definition (versioned in the protocol draft).
- Encoder and decoder with golden vectors and generated IQ fixtures.
- Live capture and decode on an RTL-SDR Blog V4 with a test transponder.
- Two-transponder ordering at 28 mm spacing.
- AMBrc / RC Hourglass (RC3) decoding, reported as `YUL`.

Next:
1. Write the PIC16F18313 hardware setup from the datasheet (`firmware/`).
2. Compare decoded sample time with an independent track sensor.
3. Speed estimation: calibrate against known speeds, or use two loops. Check
   whether real loop RSSI shows two peaks before relying on peak-to-peak.
4. Replace `passing.cpp` smoothing with a fit measured from own captures.
5. Timestamps from the sample clock with dropped-sample detection, and ppm
   calibration (V4 TCXO, optionally a GPS PPS reference).
6. Three-transponder and 150 km/h tests; detection and false-detection rates.
7. Measure CPU load on Windows and Orange Pi 4 Pro.
8. Clean-room rewrite of anything `PROVENANCE.md` flags.
9. Validate RC3 on a real AMB/RC Hourglass transponder: tune the marker score,
   beam distance and status window against a real capture, and add an RC4
   decoder (different payload code, same marker) once captures exist.
