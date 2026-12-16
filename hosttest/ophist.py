#!/usr/bin/env python3
"""hosttest/ophist.py -- which 68000 opcode handlers a run executed.

    GEN_OP_HIST=out/h ./hosttest/gen_host <game> <frames> 0 out
    python3 hosttest/ophist.py out/h.main [out/h2.main ...] [--elf fw.elf] [--top N]

Each input is the 64K-entry opcode count gen_host writes for one CPU
(<file>.main or <file>.sub). Counts of several files are added up, each file
weighted equally (normalised to its own total), so a long run does not
outweigh a short one. The opcodes are mapped to their Musashi handlers
through gwenesis/cpus/M68K/m68ki_instruction_jump_table_full.h.

Prints the handlers by share of executed instructions with the running
total and, given the firmware ELF (--elf), each handler's code size and
the running size: how much code a given share of the instructions runs
through. --cover (default 95) sets the share the closing line counts.
"""
import argparse
import os
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
JT = os.path.join(HERE, '..', 'gwenesis', 'cpus', 'M68K',
                  'm68ki_instruction_jump_table_full.h')


def handler_names():
    src = open(JT).read()
    body = src[src.index('{') + 1:src.rindex('}')]
    names = [x.strip() for x in body.split(',') if x.strip()]
    if len(names) != 0x10000:
        sys.exit('unexpected jump table size %d' % len(names))
    return names


def handler_sizes(elf):
    """Size per handler name, from the ELF: the first of the two compiles
    (main and sub) nm lists."""
    out = subprocess.run(['arm-none-eabi-nm', '-S', '-t', 'd', elf],
                         capture_output=True, text=True, check=True).stdout
    sizes = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[3].startswith('m68k_op_'):
            sizes.setdefault(parts[3], int(parts[1]))
    return sizes


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('files', nargs='+')
    ap.add_argument('--elf')
    ap.add_argument('--top', type=int, default=60)
    ap.add_argument('--cover', type=float, default=95.0)
    a = ap.parse_args()

    names = handler_names()
    share = {}
    for f in a.files:
        data = open(f, 'rb').read()
        counts = struct.unpack('<65536Q', data)
        total = sum(counts)
        if not total:
            print('%s: no instructions' % f)
            continue
        print('%s: %d instructions' % (f, total))
        for op, c in enumerate(counts):
            if c:
                share[names[op]] = share.get(names[op], 0.0) + c / total / len(a.files)
    sizes = handler_sizes(a.elf) if a.elf else {}

    ranked = sorted(share.items(), key=lambda kv: -kv[1])
    run = 0.0
    size = 0
    chosen = []
    print('%4s %-28s %7s %7s %6s %7s' % ('#', 'handler', 'share', 'total', 'bytes', 'sum'))
    for i, (n, s) in enumerate(ranked):
        run += s * 100
        size += sizes.get(n, 0)
        if run - s * 100 < a.cover:
            chosen.append(n)
        if i < a.top:
            print('%4d %-28s %6.2f%% %6.2f%% %6d %7d' % (i + 1, n, s * 100, run, sizes.get(n, 0), size))
    print('%d handlers executed; %d reach %.1f%%%s' % (
        len(ranked), len(chosen), a.cover,
        (', %d bytes' % sum(sizes.get(n, 0) for n in chosen)) if sizes else ''))


if __name__ == '__main__':
    main()
