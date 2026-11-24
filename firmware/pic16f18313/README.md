# YurLaps PIC16F18313 firmware

Empty on purpose. The hardware setup (`yurlaps_setup.inc`: pins, 5 MHz
reference, DSM, CLC, CWG, PPS) has to be written from the PIC16F18313 datasheet.
Then `python3 -I ../../tools/gen_firmware.py <ID> yurlaps.asm` generates the
firmware for a given 24-bit ID (1..16777215).
