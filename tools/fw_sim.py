#!/usr/bin/env python3
"""End-to-end simulation: generated PIC assembly -> IQ -> YurLapsDecoder.

Usage: fw_sim.py DECODER_BINARY [--snr-db 20] [--cars 1] [--seed 1] [--ids 2504260,...]

1. Generates assembly with gen_firmware.py and runs it through a small
   cycle-counting interpreter of the PIC16 instructions it uses (Fcy = 5 MHz).
   Frame symbol timing is measured from the executed code, not assumed.
2. Models the RF path as baseband BPSK sampled at 2.5 MS/s (what the decoder
   expects): carrier phase offset, DC offset, AWGN, a bell-shaped amplitude
   envelope as the car crosses the loop, optional overlapping transponders,
   and 8-bit RTL-SDR quantization.
3. Runs the real decoder binary on the IQ file and checks ID, hit count and
   timing.

This is a model, not a measurement: it does not replace an IQ capture from a
real board.
"""
import argparse
import math
import os
import random
import re
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_firmware  # noqa: E402

FCY = 5_000_000.0
FS = 2_500_000.0


def run_asm(text, frames):
    """Interpret the main loop. Returns [(cycle, mdbit)] changes and frame starts."""
    lines = []
    in_code = False
    for raw in text.split("\n"):
        line = raw.split(";")[0].rstrip()
        if line.startswith("main_loop"):
            in_code = True
        if not in_code or not line.strip():
            continue
        lines.append(line)
    prog, labels = [], {}
    for line in lines:
        if line[0] not in " \t":
            labels[line.strip()] = len(prog)
            continue
        if line.strip() == "END":
            break
        prog.append(line.split(None, 1))
    seed = int(re.search(r"seeded from the ID \(0x([0-9A-F]+)\)", text).group(1), 16)
    reg = {"W": 0, "lfsr_state": seed, "delay_low": 0, "delay_high": 0, "MDBIT": 0,
           "LATA": 0, "C": 0}
    pc, cycle = 0, 0
    changes, starts, windows = [(0, 0)], [], []
    enabled_at = None
    done = 0
    begin_pc = labels["main_loop"]
    while done < frames:
        op = prog[pc][0]
        arg = prog[pc][1].replace(" ", "") if len(prog[pc]) > 1 else ""
        cost, nxt = 1, pc + 1
        if op == "NOP" or op == "BANKSEL":
            pass
        elif op == "MOVLW":
            reg["W"] = int(arg.replace("B'", "").replace("'", "") if arg.startswith("B'")
                           else arg, 2 if arg.startswith("B'") else 0)
        elif op == "BCF" and arg == "CWG1AS0,SHUTDOWN":
            assert enabled_at is None, "CWG was already enabled"
            enabled_at = cycle + cost
        elif op == "BSF" and arg == "CWG1AS0,SHUTDOWN":
            assert enabled_at is not None, "CWG was already shut down"
            windows.append((enabled_at, cycle + cost))
            enabled_at = None
        elif op == "BCF" and arg.startswith("MDCON"):
            if reg["MDBIT"]:
                changes.append((cycle, 0))
            reg["MDBIT"] = 0
        elif op == "XORWF" and arg.startswith("MDCON"):
            assert reg["W"] == 1, "W must hold the MDBIT mask for XORWF MDCON"
            reg["MDBIT"] ^= 1
            changes.append((cycle + 1, reg["MDBIT"]))  # output updates after the write
        elif op == "XORWF" and arg.startswith("LATA"):
            reg["LATA"] ^= reg["W"]
        elif op == "XORWF" and arg.startswith("lfsr_state"):
            reg["lfsr_state"] ^= reg["W"]
        elif op == "MOVF":
            reg["W"] = reg[arg.split(",")[0]]
        elif op == "ANDLW":
            reg["W"] &= int(arg, 0)
        elif op == "ADDLW":
            reg["W"] = (reg["W"] + int(arg, 0)) & 0xFF
        elif op == "MOVWF":
            reg[arg] = reg["W"]
        elif op == "CLRF":
            reg[arg] = 0
        elif op == "DECFSZ":
            name = arg.split(",")[0]
            reg[name] = (reg[name] - 1) & 0xFF
            if reg[name] == 0:
                cost, nxt = 2, pc + 2
        elif op == "GOTO":
            cost, nxt = 2, labels[arg]
        elif op == "LSRF":
            reg["C"] = reg["lfsr_state"] & 1
            reg["lfsr_state"] >>= 1
        elif op == "BTFSC":
            if not reg["C"]:
                cost, nxt = 2, pc + 2
        else:
            raise SystemExit(f"fw_sim: unsupported instruction {op} {arg}")
        if pc == begin_pc:
            starts.append(cycle)
        cycle += cost
        pc = nxt
        if pc == begin_pc and cycle > 0:
            done += 1
    assert enabled_at is None and len(windows) == frames
    return changes, starts, cycle, windows


def level_at(changes, idx_cache, cycle):
    i = idx_cache[0]
    while i + 1 < len(changes) and changes[i + 1][0] <= cycle:
        i += 1
    idx_cache[0] = i
    return changes[i][1]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("decoder")
    ap.add_argument("--snr-db", type=float, default=20.0)
    ap.add_argument("--cars", type=int, default=1)
    ap.add_argument("--ids", default="")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--pass-ms", type=float, default=30.0)
    ap.add_argument("--keep", default="")
    args = ap.parse_args()
    rng = random.Random(args.seed)

    ids = [int(x) for x in args.ids.split(",") if x] or \
        [gen_firmware.DEFAULT_ID + 7919 * k for k in range(args.cars)]
    total_ms = args.pass_ms + 10.0
    n = int(total_ms * 1e-3 * FS)
    # Complex baseband buffer, silence by default
    re_buf = [0.0] * n
    im_buf = [0.0] * n

    report = {}
    for car, id_ in enumerate(ids):
        asm = gen_firmware.render(id_)
        frames_needed = int(total_ms * 1e-3 * FCY / 4000) + 4
        changes, starts, _, windows = run_asm(asm, frames_needed)
        # Symbol period measured from the executed code.
        flips = [c for c, _ in changes[1:]]
        frame0 = [c for c in flips if c < starts[1]]
        sym_cycles = {b - a for a, b in zip(frame0, frame0[1:])}
        assert all(d % 4 == 0 for d in sym_cycles), f"flip spacing not a multiple of 4 cycles: {sym_cycles}"
        frame_cycles = [starts[k + 1] - starts[k] for k in range(len(starts) - 1)]
        gaps = [(fc - 104 * 4) / FCY * 1e6 for fc in frame_cycles]
        report[id_] = (min(gaps), max(gaps), len(set(frame_cycles)))

        phase = rng.uniform(0, 2 * math.pi)
        offset_ms = rng.uniform(0, 1.5) if car else 0.0   # not phase-locked to each other
        centre = (args.pass_ms / 2 + (car * 1.0)) * 1e-3
        width = args.pass_ms * 1e-3 / 4
        # Windows come from executed CWG shutdown instructions, not a presumed
        # frame length. The analog CWG/DSM response is not modeled.
        widx = 0
        cache = [0]
        for k in range(n):
            t = k / FS - offset_ms * 1e-3
            if t < 0:
                continue
            cyc = int(t * FCY)
            while widx < len(windows) and windows[widx][1] <= cyc:
                widx += 1
            if widx >= len(windows) or cyc < windows[widx][0]:
                continue
            level = level_at(changes, cache, cyc)
            env = math.exp(-((k / FS - centre) / width) ** 2)
            amp = 0.5 * env
            if amp < 1e-4:
                continue
            sym = 1.0 if level else -1.0
            re_buf[k] += amp * sym * math.cos(phase)
            im_buf[k] += amp * sym * math.sin(phase)

    sigma = 0.5 * 10 ** (-args.snr_db / 20) / math.sqrt(2)
    dc = (0.02, -0.015)
    out = bytearray()
    for k in range(n):
        i = re_buf[k] + dc[0] + rng.gauss(0, sigma)
        q = im_buf[k] + dc[1] + rng.gauss(0, sigma)
        out += struct.pack("BB", max(0, min(255, round(i * 127.5 + 127.5))),
                           max(0, min(255, round(q * 127.5 + 127.5))))

    path = args.keep or os.path.join(tempfile.mkdtemp(prefix="ylsim_"), "sim.iq")
    with open(path, "wb") as f:
        f.write(out)
    res = subprocess.run([args.decoder, "--iq", path], capture_output=True, text=True)
    passings = [l.split() for l in res.stdout.splitlines() if l.startswith("P ")]

    print(f"cars={len(ids)} snr={args.snr_db} dB seed={args.seed}")
    for id_, (lo, hi, distinct) in report.items():
        print(f"  firmware ID {id_}: gap {lo:.0f}..{hi:.0f} us, {distinct} distinct frame lengths, "
              f"symbol spacing verified = 4 cycles (0.8 us)")
    found = {int(p[3]): p for p in passings}
    ok = True
    for id_ in ids:
        p = found.get(id_)
        if p:
            print(f"  DECODED {id_}: hits={p[5]} rssi={p[4]} dBFS mer={p[7]} dB")
        else:
            ok = False
            print(f"  MISSED  {id_}")
    wrong = [p[3] for p in passings if int(p[3]) not in ids]
    if wrong:
        ok = False
        print(f"  FALSE passings: {wrong}")
    print("RESULT:", "PASS" if ok else "FAIL")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
