# YurLaps Decoder

Open decoder for the YurLaps transponder protocol (**YLP-1**), built for an
RTL-SDR and a 5 MHz loop. It also decodes AMBrc / RC Hourglass transponders
("RC3") and reports them as `YUL`. Everything here is YurLaps' own work except
where `PROVENANCE.md` says otherwise. External libraries keep their own
licenses.

## Status

Verified on real hardware (one test board and an RTL-SDR Blog V4):
- A transponder frame is decoded from a live IQ capture, CRC valid.
- Moving transponders produce one passing each, with no false IDs.
- Two transponders 28 mm apart are separated and ordered correctly.

Not yet measured: timing accuracy against an independent sensor, 150 km/h
passes, three transponders, loop-speed estimation, long-run CPU load.
This repo has no flashable transponder firmware yet, see `firmware/README.md`.

## YLP-1 at a glance

- Coherent BPSK, 1.25 Msym/s, received at 2.5 MS/s IQ around 5 MHz.
- Frame of 104 symbols: 4 init, 16 marker (`0xF9A8`), 80 FEC, 4 tail (`0 1 1 0`).
- Payload: 24-bit non-zero ID (1..16777215) + CRC16 (seed `0x594C`), whitened,
  then K=7 rate-1/2 tail-biting convolutional code (133/171 octal).
- A passing needs at least two valid frames of the same ID within a 40 ms group.

Full details: `docs/YURLAPS-PROTOCOL-DRAFT.md`.

## AMBrc / RC Hourglass

Same frame geometry, marker `0x51E4`, differential BPSK payload with a 24-bit ID
and an 8-bit status byte behind a K=24 rate-1/2 code. Reported as `YUL` like
every other transponder; status and validation messages are filtered out.
Encoder, decoder, beam-search correction and the status blacklist are in
`decoder-native/src/rc3.cpp`. Notes: `docs/RC3-AMB-NOTES.md`.

## Layout

| Path | Contents |
|---|---|
| `decoder-native/` | C++20 decoder, RTL-SDR backend, ZeroMQ publisher, tests |
| `docs/` | Protocol draft and roadmap |
| `tools/` | Firmware frame generator, firmware timing simulator, IQ simulator |
| `firmware/` | Transponder firmware notes (hardware setup still to be written) |
| `PROVENANCE.md` | Origin and license status of each part |

## Build

See `decoder-native/README.md`. The GitHub workflow builds `YurLapsDecoder.exe`
for Windows, with `librtlsdr` built from the RTL-SDR Blog fork (needed for V4).

## Quick start (Windows, RTL-SDR Blog V4)

1. Install the Blog driver with Zadig on the dongle (WinUSB).
2. `YurLapsDecoder.exe --rtl <serial> 28 --debug --record capture.iq`
3. Stop with Ctrl+C. Replay later: `YurLapsDecoder.exe --iq capture.iq --debug`.
