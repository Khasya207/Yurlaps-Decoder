# YurLaps transponder firmware

There is currently **no flashable firmware in this repo.** The earlier PIC16F18313
files were removed for license reasons (see `../PROVENANCE.md`).

What remains is the frame generator: `../tools/gen_firmware.py <ID> <out.asm>`
produces the YLP-1 frame code (4 cycles per symbol, LFSR jitter, CWG shutdown
between frames). It includes `yurlaps_setup.inc`, the hardware setup, which must
be written from the PIC16F18313 datasheet and is not in the repo yet.
`../tools/fw_sim.py <decoder-binary>` simulates the generated frame timing and
runs it through the decoder.
