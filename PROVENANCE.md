# Provenance

Status of each part of this repository. "Independent implementation" means
written for the YLP-1 spec in `docs/`, **not** a strict clean-room: the authors
of this repo have read public OpenStint documentation. This is not legal advice.

| Part | Origin | Open questions |
|---|---|---|
| `decoder-native/src/yurlaps.cpp` (YLP-1 FEC/CRC) | Written for YLP-1 | None known |
| `decoder-native/src/iq.cpp` (detector) | Written for YLP-1 and independent AMB/RCH IQ analysis | RCH capture validation remains pending; quality gates reject weak candidates |
| `decoder-native/src/passing.cpp` | Written for this repo | Smoothing/threshold choices were influenced by OpenStint behaviour; rewrite from own measurements before claiming independence |
| `tools/gen_firmware.py`, `tools/fw_sim.py` | Written for YLP-1 | None known |
| Frame layout (init / Barker-13 / pad / FEC / tail) | Follows the publicly documented layout of the transponder protocol this project references; FEC, CRC seed, whitening, tail pattern and firmware are YurLaps' own | Frame structure treated as a technical fact; not legal advice |
| `decoder-native/src/rchourglass_iq.cpp` and RCH scanner | Independent clean-room implementation from protocol facts and RF/IQ measurements | No OpenStint or RC Hourglass source, binary, or linked library is included; status semantics and field ordering require further validation against authorized captures |

## Removed

The earlier PIC16F18313 firmware files were removed because their register
setup resembled the third-party RC Hourglass firmware, which has its own
license. The test board is the author's own PCB design, but the old setup code
is not. The transponder hardware setup will be rewritten from the PIC16F18313
datasheet (`yurlaps_setup.inc`, not yet written).

Files with those sources and older OpenStint-derived decoder code remain in the
git history of this repository. A clean release needs a fresh history, see below.

`LICENSE` covers this repository's own code.
