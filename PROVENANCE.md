# Provenance

Status of each part of this repository. "Independent implementation" means
written for the YLP-1 spec in `docs/`, **not** a strict clean-room: the authors
of this repo have read public OpenStint documentation. This is not legal advice.

| Part | Origin | Open questions |
|---|---|---|
| `decoder-native/src/yurlaps.cpp` (YLP-1 FEC/CRC) | Written for YLP-1 | None known |
| `decoder-native/src/rc3.cpp`, `rc3.hpp` (AMBrc/RC3) | Written for this repo from the public frame description and from round-tripping against a reference decoder; status and blacklist behaviour follow OpenStint | Not a port: no OpenStint code or license file is included, review before claiming independence |
| `decoder-native/src/iq.cpp` (detector) | Written for YLP-1 | Review constants for similarity to third-party code |
| `decoder-native/src/passing.cpp` | Written for this repo | Smoothing/threshold choices were influenced by OpenStint behaviour; rewrite from own measurements before claiming independence |
| `tools/gen_firmware.py`, `tools/fw_sim.py` | Written for YLP-1 | None known |
| Frame layout (init / Barker-13 / pad / FEC / tail) | Follows the publicly documented layout of the transponder protocol this project references; FEC, CRC seed, whitening, tail pattern and firmware are YurLaps' own | Frame structure treated as a technical fact; not legal advice |
| RC3 frame facts (marker, interleave, polynomials, status bytes) | Public knowledge about AMB/RC Hourglass transponders, verified by round trip | Same: facts, not code |

## AMB / RC Hourglass

RC3 support was written from scratch in plain C++ (no libfec, no liquid-dsp, no
vendored sources). Git history and comments may still show the OpenStint source
tree as a reference for behaviour; `docs/RC3-AMB-NOTES.md` records what was
taken from it. No license file of another project is copied into this repo.

## Removed

The earlier PIC16F18313 firmware files were removed because their register
setup resembled the third-party RC Hourglass firmware, which has its own
license. The test board is the author's own PCB design, but the old setup code
is not. The transponder hardware setup will be rewritten from the PIC16F18313
datasheet (`yurlaps_setup.inc`, not yet written).

Files with those sources and older OpenStint-derived decoder code remain in the
git history of this repository. A clean release needs a fresh history, see below.

`LICENSE` covers this repository's own code.
