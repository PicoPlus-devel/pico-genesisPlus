# gwenesis core — port notes

This directory is a vendored copy of upstream
[bzhxx/gwenesis](https://github.com/bzhxx/gwenesis) @ `168e466` ("Major
update"), lightly patched for the RP2350 port. The goal is that every
difference from upstream is mechanical, documented here, and re-appliable
to a future upstream update. The sound architecture around the core
(catch-up timestamps, core1 offload, resampling) lives outside the core in
`port/` — the core itself keeps upstream's `GWENESIS_AUDIO_ACCURATE=1`
semantics untouched.

Files NOT copied from upstream: `cpus/Z80/Debug.c`, `cpus/Z80/ConDebug.c`
(debugger, needs AY8910/Console headers that don't exist), `cpus/Z80/Z80.o`
(stray object file).

New files (not upstream): `gwenesis_port.h`, `sound/luts/*.h` (generated
by `hosttest/lutgen`), `cpus/M68K/s68kcpu.c` and `s68ki_cycles_full.h` (the
Sega CD sub CPU, see m68kcpu.c below), `cpus/M68K/gen_dispatch.py` and
the `m68ki_fused.h` it generates (see "Fused dispatch" below),
`CMakeLists.txt`, this file.

## Build contract

The port always defines: `GWENESIS_PICO=1`, `TABLES_FULL=1`,
`GNW_TARGET_MARIO=0`, `GNW_TARGET_ZELDA=0`,
`GWENESIS_PIXEL_FMT=555|444|565`, and on the Linux harness additionally
`GWENESIS_HOST=1`. `GWENESIS_Z80_DIVISOR` (default 14) overrides the Z80
clock divisor. `#pragma GCC optimize("Ofast")` sites (guarded by the GNW
defines, so inactive) are replaced by per-file `-O2` in CMake.

Pico builds additionally define `GWENESIS_LUTS_IN_RAM=1`: XIP flash
bandwidth is the scarce resource (the M68K dispatch tables, the PSRAM ROM
and — in offload mode — core1's synthesis all share the QMI port and a
16 KB XIP cache), so tables read on per-sample/per-instruction hot paths
must not live in flash. The three big YM2612 LUTs get per-game heap
copies (`ym2612_luts_init_ram`, called from `port/buffers.c`); small hot
const tables are placed in RAM at all times via `GW_SRAM_DATA`
(`__not_in_flash`). Leaving these in flash measurably drops core0 below
60 fps in DAC-heavy games (Sonic, Xeno Crisis).

## Patches, by file

### `gwenesis_port.h` (new)
Single adaptation point: SRAM/flash placement macros (`GW_SRAM_FUNC`,
`GW_IN_FLASH` — no-ops on the host), the CRAM→pixel conversion macro set
per display format (RGB565 host / RGB555 HSTX / RGB444 PicoDVI) including
the shadow/highlight mask and the H32 4→5 upscale channel spread macros,
and the sound-seam prototypes (`gwsnd_ym_write` / `gwsnd_ym_read` /
`gwsnd_psg_write`) implemented in `port/gwsnd_core0.c`.

### `bus/gwenesis_bus.c`
- `ROM_DATA` static 8 MB array → `const unsigned char *` pointing into
  PSRAM/XIP flash; new `rom_addr_mask` (pow2ceil(size)−1) bounds/mirrors
  every fetch. `M68K_RAM`/`ZRAM` → extern pointers allocated per game by
  `port/buffers.c` (freed on menu return — non-PSRAM boards need the SRAM
  heap for the menu).
- New `load_cartridge(const unsigned char *, size_t)` variant: no memcpy,
  no ROM_SWAP (pico_shared pre-byte-swaps), sets pointer+mask, resets the
  TMSS latch (survives relaunch-without-reboot on PSRAM boards). Once the
  mask is known it calls `gwmapper_reset()` (`port/gwmapper.c`), which puts
  the ROM page table behind `FETCH*ROM` back to its power-on banks — before
  `set_region()`, which reads the header through it.
- `power_on()`: `memset(&m68k, 0, sizeof m68k)` before `m68k_init()` —
  stale context crashed relaunches (fix carried over from the old port).
- The 6 sound-chip call sites route through the `gwsnd_*` seam with their
  exact `m68k_cycles_master()` timestamps.
- `set_region()` now publishes the console region as VDP status bit 0
  (`VERSION_PAL`) instead of leaving it commented out. The VDP's own
  vcounter and vblank logic already read that bit, so until now every PAL
  branch in `gwenesis_vdp_mem.c` was unreachable. Note the VDP's `mode_pal`
  is *not* the console region despite the name -- it is `REG1_PAL`, the
  240-line display bit, and stays driven by the game.
- `NONE` enum renamed `NONE_` (collides with pico_shared `SaveStateTypes`).
- `GW_SRAM_FUNC` on `m68k_read/write_memory_8/16/32`.
- Cartridge save RAM, all of whose logic lives in `port/gwsram.c`; the core
  only routes to it:
  - `gwenesis_bus_map_address()`: the `range < 0x80` arm returns `SRAM_ADDR`
    when `gwsram_hit(address)`, else `ROM_ADDR` as before. The test is one
    subtract and one compare, and can never match on a cart without save
    RAM, so ordinary ROM reads pay a failed compare.
  - `gwenesis_bus_map_io_address()`: `$A13xxx` (the /TIME region, which
    carries the save RAM control register at `$A130F1`) now returns
    `TIME_CTRL`. Upstream's `address & 0x1000` test routed it to the Z80
    control registers, where it matched neither BUSREQ nor RESET and did
    nothing beyond a `z80_sync()`; reads got `z80_read_ctrl()`'s `0xFF`
    default, which the `TIME_CTRL` read case returns unchanged.
  - `SRAM_ADDR` / `TIME_CTRL` cases in `gwenesis_bus_read_memory_8/16` and
    `gwenesis_bus_write_memory_8/16`. A `TIME_CTRL` write other than
    `$A130F1` goes on to the ROM mapper (`gwmapper_bank_write()`), which owns
    the bank registers `$A130F3-$FF` (and Pier Solar's `$A13001-$0B`,
    `port/gwpier.h`, whose EEPROM also answers the `TIME_CTRL` byte read).
- Sega CD and MD+ (`scd/PORTING.md`), all under `GENESIS_SEGACD` and all on
  paths a plain cartridge never takes:
  - `gwenesis_bus_map_io_address()`: `$A12000-$A120FF` returns the new
    `MCD_CTRL` in a CD session (`gwcd_bus_mode & GWCD_BUS_SCD`), whose
    read/write cases call `gwcd_m68k_io_*` (the gate array).
  - `ROM_ADDR` write cases: upstream dropped every write below `$800000`. In
    a CD or MD+ session they go to `gwcd_m68k_write8/16` (PRG-RAM, Word-RAM,
    the MegaSD registers); a plain cartridge still drops them.

### `bus/gwenesis_bus.h`
- The address-class enum gains `MCD_CTRL` (Sega CD gate array, see above).
- `enum gwenesis_bus_pad_button` gains `PAD_Z`, `PAD_Y`, `PAD_X`, `PAD_M`
  (bits 8-11 of `button_state[]`, see `io/gwenesis_io.c`).
- `GWENESIS_AUDIO_BUFFER_LENGTH_PAL` 1056 → **1072**: a PAL frame
  generates up to 313·3420/1009 = 1060.9 samples; upstream's end-of-frame
  top-up overflowed both audio buffers by ~5 samples.
- `Z80_FREQ_DIVISOR` overridable via `GWENESIS_Z80_DIVISOR` (upstream 14 ≈
  7% fast Z80; 15 is hardware-exact MCLK/15 — affects XGM1 PCM pitch, keep
  14 for upstream parity until A/B-tested on hardware).

### `vdp/gwenesis_vdp_mem.c` (region)
- `gwenesis_vdp_reset()` preserves status bit 0 rather than clearing it:
  `set_region()` runs from `load_cartridge()`, i.e. before
  `reset_emulation()`, so a plain `= 0x3C00` would drop the region on every
  game start.

### `cpus/M68K/m68k.h`
- `GWENESIS_PICO` branch: `ROM_DATA` as const pointer + masked
  `FETCH8/16/32ROM` macros.
- ROM bank switching for carts larger than 4 MB (Super Street Fighter II and
  Everdrive-"SSF" homebrew): `FETCH8/16/32ROM` index a table of sixty-four
  128 KB pages, `gw_rom` in `port/gwmapper.h`, instead of the single pointer
  (an SSF2 bank of 512 KB fills four; the finer grain is for the Sega CD,
  which maps its BIOS, PRG-RAM window and Word-RAM halves here). Every
  cartridge-ROM read in the core goes through these three macros — 68000
  instruction fetch, `m68ki_read_*`, PC-relative reads, the bus (and with it
  the Z80 bank window) and VDP DMA — so none of those needed touching. For a
  cart without the mapper the table reproduces `ROM_DATA[A & rom_addr_mask]`
  exactly: every existing test ROM renders and sounds byte-identical. Table
  and mask share a struct, so a fetch site needs one base address where it
  used to need two; this made the opcode handlers 24 KB smaller. Built with
  `-DGENESIS_ROM_MAPPER=0` the old macros return, for a frame-rate A/B.
  The page table is also what lets a ROM too large for PSRAM live half in
  flash, half in PSRAM (`romflash.cpp`): a bank never straddles the two.
  This file is CRLF, like `m68kcpu.{c,h}`.
- `cpu_memory_map memory_map[256]` (5 KB) compiled out of
  `m68ki_cpu_core` — every reader is inside `#if 0` in m68kcpu.h.
- **Bug fix**: `m68k_read_pcrelative_8/16/32` always read `FETCH*ROM`, so
  code running in work RAM that used `d(PC)` or `d(PC,Xn)` read the ROM
  mirror instead of its own tables. They now take the same
  `(A & 0x800000) ? RAM : ROM` split as the immediate fetch. Sega CD main
  programs run from `$FF0000` and depend on it. Of the test ROMs only
  *Virtua Racing* renders differently (it runs code from RAM).
- `m68k_end_timeslice()` declared (see m68kcpu.c).
- Under `GWENESIS_S68K` (the Sega CD sub CPU, `s68kcpu.c`): immediate and
  PC-relative reads go through the sub CPU's page map,
  `port/scd_s68k_mem.h`.

### `cpus/M68K/m68kcpu.h`
- `m68ki_read_8/16/32` short-circuit everything below `$800000` straight to
  `FETCH*ROM`, so a 68000 data read never reaches `m68k_read_memory_*` and
  therefore never reaches the bus mapper. Cartridge save RAM lives in that
  window, so these three now test `gwsram_hit()` first and go to
  `gwsram_read8/16` (the 32-bit one delegates to `m68k_read_memory_32`,
  which maps each word separately and so handles a read straddling the
  ROM/save-RAM boundary).

  Without this the writes land — `m68ki_write_*` already routes everything
  below `$FF0000` through `m68k_write_memory_*` — but every read-back
  returns the ROM mirror, so a game stores its save and then cannot see it.
  `hosttest`'s `GEN_SRAM_SELFTEST` reads through `m68ki_read_8` (via the
  `gwenesis_host_cpu_read8` hook in m68kcpu.c) precisely because checking
  only the bus entry point passes while every real game fails.

  This is the one part of save RAM that can cost frames: it is inlined into
  every opcode handler that reads memory. `gwsram_hit()` is wrapped in
  `__builtin_expect(..., 0)` so the save-RAM path stays off the straight-line
  fall-through, and the whole test compiles away under
  `-DGENESIS_CART_SRAM=0` for an on-hardware A/B (see the README).

  Still bypassed, deliberately: `m68k_read_immediate_*` and
  `m68k_read_pcrelative_*`. Both are instruction-stream fetches, and PC
  relative displacement is +/-32 KB, so neither can reach save RAM from
  code running in ROM.

### `cpus/M68K/m68kcpu.h` (sub CPU)
- Under `GWENESIS_S68K`, `m68ki_read/write_8/16/32` go straight to the sub
  CPU's page map (`s68k_read*/s68k_write*`), without any of the main CPU's
  ROM, RAM or save-RAM shortcuts.

### `cpus/M68K/m68kcpu.c`
- `GW_SRAM_FUNC` on `m68k_run` (dispatch loop only). The opcode handlers
  and the `TABLES_FULL` const tables stay in flash; Sega CD builds read one
  table per instruction instead of two, see "Fused dispatch" below.
- `m68k_run()` loops on `m68k.cycle_end` instead of its local `cycles`
  argument, and the new `m68k_end_timeslice()` sets `cycle_end` to the
  current count, so a memory handler can stop the CPU after the current
  instruction. The Sega CD uses it to hand over between the two 68000s
  (PicoDrive's `SekEndRun`). One extra load per instruction; cartridge
  output is unchanged.
- Under `GWENESIS_S68K`: `MUL (1)` (the sub CPU counts its own 12.5 MHz
  cycles, not master clocks) and the cycle table `s68ki_cycles_full.h`.
- Wait-loop skipping, Sega CD only (`GENESIS_SEGACD`; `-DGWCD_IDLE_SKIP=0`
  turns it off). `m68ki_branch_8/16` (m68kcpu.h) call an idle check on a
  taken backward Bcc/BRA (not DBcc, not BSR: `M68KI_LOOP_BRANCH`); the rest
  of the CPU's run is then skipped -- the time passes, nothing executes --
  when the loop can only repeat itself until the run ends:
  - sub CPU (`s68ki_idle_check`, s68kcpu.c): the same loop head with the
    same registers and flags, no memory write that changed anything, no
    read with a side effect (the CDC ports). Every run ends at the next CD
    event, and nothing else runs during it, so this is exact. The sub CPU
    is then also parked (`gwcd_s68k_park`, port/scd.c) until something
    could end the loop -- otherwise the scheduler would start it again every
    scanline, which on the Pico costs more than the loop did and keeps
    PicoDrive's own poll detection from ever firing. A loop on the
    stopwatch or the PCM playback position is not parked, and sees the
    change up to one run (a scanline) late.
  - main CPU (`m68ki_idle_check`, m68kcpu.c), only while `gwcd_m68k_idle`
    is set (a Sega CD session; 0 for cartridges, which then pay one flag
    test per backward branch): a loop of exactly one test instruction on
    work RAM and the branch back -- the usual wait for vertical blank.
  Cartridge output is byte-identical; Sega CD frames are identical, audio
  moves by at most a scanline where a loop's exit does.
- New file `s68kcpu.c` compiles this core a second time as the Sega CD sub
  CPU: `GWENESIS_S68K=1`, `#define m68k s68k`, every exported name renamed.
  This is how Genesis Plus GX, which this Musashi fork comes from, runs it.
  `s68ki_cycles_full.h` is the generated `m68ki_cycles_full.h` with each
  `*7` turned into `*1` (CRLF kept). It also holds the sub CPU's idle
  check (above).
- Host-only `gwenesis_host_cpu_read8()` test hook exposing `m68ki_read_8`
  (see the m68kcpu.h note above). Compiled out of the firmware.
- Host-only `m68k_op_hist` (`s68k_op_hist` in the sub CPU's compile): when
  set, `m68k_run` counts the opcodes it executes (`GEN_OP_HIST`, see
  `hosttest/`). Compiled out of the firmware.

### Fused dispatch (`m68kconf.h`, `m68kops.h`, `m68kcpu.c`)

Sega CD builds only (`GENESIS_SEGACD`, i.e. the HSTX builds); the others
keep upstream's tables.

- Upstream's `TABLES_FULL` dispatch reads, per instruction, a pointer from
  a 256 KB jump table and a byte from a 64 KB cycle table. With the sub CPU
  there are two sets, all in flash and read through the 16 KB XIP cache
  that the handlers, the PSRAM ROM, PRG-RAM and Word-RAM go through as
  well. On the Fruit Jam, in *The Terminator*'s intro video, the cache
  misses about 2.5 times per emulated instruction: nearly every table read
  is a miss, so what counts is the number of table reads per instruction.
- `M68KI_FUSED_DISPATCH` (m68kconf.h) reads one table per CPU instead
  (`m68ki_fused`, 256 KB), whose entry per opcode holds the handler and its
  base cycles. On the Pico a handler sits in flash, so its address less
  `XIP_BASE` takes 24 bits, and the cycles (at most 36) go in bits 26-31;
  `USE_CYCLES` multiplies them by `MUL`. The harness, with 64-bit
  pointers, keeps the cycles in the top byte. Every opcode runs the same
  handler and costs the same cycles as before. Every handler has to stay
  in flash: an SRAM address does not fit the entry.
- The cycles charged are those of `REG_IR` after the handler, as before:
  `m68k_set_irq_delay()` runs the next instruction from inside a handler
  and leaves its opcode in `REG_IR`, so `M68KI_EXECUTE()` reads the entry
  again when `REG_IR` changed.
- `m68kops.h` leaves its jump-table include out under the flag, and
  `m68kcpu.c` the cycle table: `CYC_INSTRUCTION(ir)`, a macro with an
  argument here instead of the table's name, takes the cycles from the
  fused table for the rare paths that need them (exceptions,
  `m68k_cycles()`, `m68k_set_irq_delay()`). The two cycle tables were 128 KB
  of flash, room that a board with 4 MB and no PSRAM needs for 2 MB games.
- The table body, `m68ki_fused.h`, is generated by `gen_dispatch.py` from
  `m68ki_instruction_jump_table_full.h` and `m68ki_cycles_full.h`
  (`s68ki_cycles_full.h` is checked against them), as runs of opcodes for
  GCC's range initializers. `hosttest/build.sh check` fails when it is out
  of date.
- Measured on the Fruit Jam with a `-DGWCD_PERF=1` build (see "Measuring"
  in `scd/PORTING.md`), emulation time per frame against the original
  tables: *The Terminator*'s intro video 43.5 to 39.6 ms (cache misses per
  frame 69,500 to 57,500), the BIOS screen 26.2 to 25.8 ms, *Sonic CD*'s
  title 23.6 to 22.9 ms, and *Sonic 2* in play 13.2 to 12.3 ms.
- Tried and dropped, all measured the same way:
  - A shared 2-byte index table for both CPUs, with small per-handler
    pointer and cycle arrays: 378 KB less flash, but three reads per
    instruction; slower (*The Terminator* 49.9 ms).
  - The fused table read through the XIP window that bypasses the cache
    (`0x14000000`), so that its misses do not evict code: slower
    everywhere (*The Terminator* 45.7 ms). Enough of its reads hit.
  - The most used handlers (95% of the instructions, 22 KB) or the Sega
    CD's scheduler and gate-array handlers (5.7 KB) in SRAM: with a disc
    running, 1 KB of the SRAM heap is left, so neither fits.
- `-DM68KI_FUSED_DISPATCH=0` (a CMake option of the same name) restores
  the original tables, for a frame-rate A/B.

### `cpus/Z80/Z80.c`
- **Bug fix**: the `GENESIS` opcode-fetch path declared
  `extern byte *Z80_RAM[]` (an 8-entry page table) and indexed
  `Z80_RAM[A>>13]`, but z80inst.c defines `Z80_RAM` as a single base
  pointer — any opcode fetch at A ≥ 0x2000 dereferenced garbage (Xeno
  Crisis executes its driver from the 2000-3FFF RAM mirror; caught by
  ASan in the host harness). `OpZ80` now fetches RAM/mirror below 0x4000
  and falls back to full `RdZ80` decode above.

### `sound/z80inst.c`
- **Bug fix**: `z80_start()` did not clear `Z80_BANK` (or `current_timeslice`).
  The firmware starts a new game without rebooting, so the previous game's
  bank left the Z80's 32 KB window into 68000 space pointing at the wrong
  address — a sound driver reading its samples through that window (XGM)
  got garbage, and Xeno Crisis launched as a second game showed a black
  screen. Upstream masks this with an `assert(0)` in
  `gwenesis_bus_map_z80_address` that is compiled out on the Pico.
- **Bug fix** (carried over from the old port): the Z80 RESET register
  handler pulsed the Z80 on *every* non-zero write; SGDK writes this
  register repeatedly (`Z80_getAndRequestBus` polling), restarting the
  driver forever — SGDK games hung at boot. Reset is now edge-triggered
  (pulse only on asserted→deasserted).
- The 3 chip call sites route through the `gwsnd_*` seam, preserving the
  sub-timeslice timestamps `zclk + current_timeslice − ICount·divisor`
  (this is what makes DAC PCM and XGM sample-accurate).
- `GW_SRAM_FUNC` on `RdZ80`/`WrZ80`/`z80_run`.

### `sound/ym2612.c`
- The three runtime-built LUTs (`tl_tab` 26 KB, `sin_tab` 4 KB,
  `lfo_pm_table` 16 KB, all built with libm) become generated const
  arrays in flash (`sound/luts/*.h`, emitted and checked by
  `hosttest/lutgen`); `init_tables()` keeps only the integer DETUNE
  table. `GWENESIS_HOST_LUTGEN=1` restores the original builders for the
  generator itself.
- Under `GWENESIS_LUTS_IN_RAM` the flash arrays become masters
  (`*_flash`) with per-game RAM working copies wired up by
  `ym2612_luts_init_ram()` (see the build-contract section for why).
- Small per-sample const tables (`sl_table`, `eg_inc`,
  `eg_rate_select/shift`, `lfo_samples_per_step`) placed in RAM via
  `GW_SRAM_DATA`.
- `GW_SRAM_FUNC` on `YM2612Update`/`ym2612_run`/`YM2612Write`/`YM2612Read`.
- **Bug fix**: `YM2612Init()` clears the chip state, DETUNE table included,
  but upstream built that table only once, in the first `init_tables()`.
  Every game after the first one since boot (the firmware starts games
  without rebooting) played its FM without detune. The table is now built
  by `build_detune_table()` at the end of every `YM2612Init()`.
- No other synthesis-logic changes.

### `sound/ym2612.h`, `sound/gwenesis_sn76489.h`
- Audio buffer externs become pointers under `GWENESIS_PICO` (allocated
  per game by `port/buffers.c`).

### Audio buffer bounds (both chips)
- `ym2612_run()` / `gwenesis_SN76489_run()` clamp the per-frame sample
  index to `GWENESIS_AUDIO_BUFFER_MAX`. Both derive the index from a
  caller-supplied master-clock timestamp, so a bad timestamp wrote past
  the audio buffers and corrupted the heap — a failure that only surfaced
  much later inside malloc/free. `gwenesis_audio_report_clamp()` (port)
  prints the offending index/timestamp once per chip.

### `sound/gwenesis_sn76489.c`
- **Bug fix**: `WhiteNoiseFeedback` was never initialized, so the noise
  LFSR shifted in zeros and the white-noise channel (drums, waves,
  explosions) went silent. Set to `0x0009` (bits 0+3, the SMS2/Genesis
  tap pattern) in `gwenesis_SN76489_Reset()`.
- `GW_SRAM_FUNC` on Update/run/Write; `GW_SRAM_DATA` on
  `PSGVolumeValues`.

### `cpus/Z80/Tables.h`
- `GW_SRAM_DATA` on the per-instruction tables (`Cycles*`, `ZSTable`,
  `PZSTable`, ~1.8 KB). `DAATable` (4 KB) stays in flash — the DAA
  opcode is rare.

### `io/gwenesis_io.c`
- **Bug fix**: new `gwenesis_io_reset()` (called from `reset_emulation()`).
  `io_reg[]` and the pad shadow were static initialisers only and never
  re-initialised, so a second game inherited the previous game's port
  direction / TH-select masks and mis-read the pads at boot (Space
  Invaders '91 rendered corrupt when launched after another game). The
  region/version byte is preserved because `set_region()` sets it per ROM.
- **6-button pad** (upstream only has the 3-button protocol). `button_state[]`
  widens from `unsigned char` to `unsigned short`: the low byte is unchanged
  (S A C B R L D U), bits 8-11 carry Z Y X Mode, PicoDrive's MXYZ layout.
  `gwenesis_io_set_six_button(pad, on)` switches ports 1 and 2; with it off the
  read path is the upstream one, bit for bit. With it on, TH rising edges on
  the data port are counted as in PicoDrive (`read_pad_6btn()`,
  `io_ports_write()`): the third TH-low read returns `SA 0000` (the 6-button
  ID), the TH-high read after it `CB MXYZ`, the next TH-low read `SA 1111`.
  The count restarts once the data port has not been written for more than
  25 lines (~1.6 ms, PicoDrive's `PAD_DELAY`), checked lazily from the
  `(frame_counter, scan_line)` stamp of the last write, so the frame loop needs
  no per-line hook. `gwenesis_io_reset()` clears the count and switches both
  ports back to 3 buttons; the port sets the pad type after
  `reset_emulation()`. Verified with `GEN_PAD_SELFTEST=1` (every read of the
  sequence plus the reset, within a frame and across NTSC and PAL frame
  ends) and the *6 Button Controller Demo* ROM, which prints each TH cycle.

### `vdp/gwenesis_vdp_mem.c`
- `VRAM` → extern pointer (port-allocated).
- `gwenesis_vdp_reset()` also clears `fifo[]` and `hvcounter_latch`, which
  upstream missed (same inter-game staleness class as the two above).
- The 4 inline CRAM→RGB565 conversions → `GWENESIS_CRAM_TO_PIXEL()`
  (format selected by `GWENESIS_PIXEL_FMT`).
- `GW_SRAM_FUNC` on `gwenesis_vdp_vram_write`, `gwenesis_vdp_hcounter`,
  `gwenesis_vdp_read/write_memory_16`.
- 68000-to-VRAM DMA in a Sega CD session (`GENESIS_SEGACD`): the source
  goes through `dma_m68k_cd()`, an out-of-line helper in flash that reads
  with `gwcd_dma_read16()` (PicoDrive's DmaSlow: Word-RAM is read one word
  late and wraps in its bank, the 1M cell image through the cell mapping).
  Cartridge DMA keeps upstream's switch.
- Interlace layout of the HV counter's V byte (Sega manual, as in GPGX):
  V6..V0,V7 in interlace mode 2, V7..V1,V8 in mode 1, computed by the
  out-of-line `hvcounter_interlace_vc()` only while `REG12` bit 1 is set.
  The counter body moved into a forced-inline `hvcounter_read()` that both
  internal call sites use, with `gwenesis_vdp_hvcounter()` as a wrapper: with
  the interlace test added, GCC otherwise split the counter into flash
  (`.part.0`) and every game's HV reads paid a flash call. The interlace
  field flag (status bit 4) needs no core change: `port/frame_loop.inc`
  flips it in `gwenesis_vdp_status` at each vblank while interlace is on and
  clears it otherwise, as PicoDrive does, and `gwenesis_vdp_reset()` already
  clears it between games.

### `vdp/gwenesis_vdp_gfx.c`
- The 16-bit renderer (upstream's Game & Watch branch) is selected under
  `GWENESIS_PICO`; the 24-bit desktop branch compiles out.
- Pixel-format parametrization: highlight mask and `SPACE`/`CONV` (H32
  4→5 upscale) come from `gwenesis_port.h`. The 565 `SPACE` red mask is
  widened from upstream's `0xe800` to the full field so shadowed pixels
  keep their low red bit.
- `buffer_line_H32`/`scaled_buffer_line` made `static` (1.1 KB of stack
  per H32 scanline vs the 3 KB core0 stack).
- **Bug fix**: `draw_line_aw()` drew the window plane starting where plane A
  stopped, which is only where the window starts when it sits on the right.
  With the window on the left (`REG17` bit 7 clear) plane A runs to the right
  edge, so the window was drawn from there on — up to `HPOS*16` bytes past
  the end of `render_buffer`, over the globals that follow it. It now starts
  at `Window_first`. Found by ASan on Demons of Asteborg's pause screen; none
  of the other test ROMs use a left window, and their output is unchanged.
- **Interlace** (upstream returned early, so the screen froze). Mode 1 and
  the non-interlaced `LSM 10` setting draw as a progressive frame. Mode 2
  (`LSM 11`, double resolution) draws the even field of its 448-line picture
  into the 224-line framebuffer, as PicoDrive does: stable, no flicker, but
  details on odd lines are not shown. The mode-2 arithmetic is a
  `const int im2` parameter on the plane, sprite and pattern helpers
  (`fetch_pattern_row()`: 64-byte 8x16 cells, 10-bit name, vertical flip over
  16 rows; VSRAM and sprite Y in 448-line units, sprite Y offset 256). It is
  always a literal, so the normal path folds back to upstream's arithmetic.
  Upstream's `gwenesis_vdp_render_line()` body became the inline
  `render_line(line, im2)`. The new `gwenesis_vdp_render_line()` branches
  where upstream returned: mode 2 goes to `render_line_im2()`, a second,
  out-of-line copy, also in SRAM (`GW_SRAM_FUNC`, ~8.3 KB of text). From
  flash it was measured on a Fruit Jam at 378 MHz: Sonic 2 two-player ran at
  57 fps with audio underruns (fine at 504 MHz), because its working set
  competes with the PSRAM ROM for the 16 KB XIP cache. Net cost +8.5 KB SRAM
  text (the mode-2 copy, plus ~190 B of register-allocation change in the
  normal copy and the HV counter above); bss unchanged; output of every
  non-interlaced test ROM byte-identical.
- `GW_SRAM_FUNC` on `gwenesis_vdp_render_line`, `draw_line_b`,
  `draw_line_aw`, `draw_sprites`, `draw_sprites_over_planes`,
  `blit_4to5_line` (the four helpers are inlined into the two renderers, so
  only those and `blit_4to5_line` are placed), and on `render_line_im2`.

## Known limitations (unchanged from upstream)

- Interlace mode 2 shows only the even field (see `vdp/gwenesis_vdp_gfx.c`
  above). Neither field alternation nor blending is offered: the framebuffer
  has room for one 224-line field only.
- ROM bank switching (`port/gwmapper.h`) switches 512 KB pages, so a 32-bit
  read of the last word of a remapped page takes its low half from whatever
  follows that bank in memory rather than from the next page. Splitting
  `FETCH32ROM` into two lookups would slow every game; no known code reads
  across a bank boundary.
- No serial EEPROM (Wonder Boy in Monster World, NBA Jam, Micro Machines
  2, Mega Man: The Wily Wars). Those carts declare a two-byte range in the
  same header field save RAM uses; `gwsram_detect()` recognises them and
  leaves the window unmapped, so they behave as they did before save RAM
  existed. Supporting them needs an I2C device model and a per-game table.
- Cartridge save RAM is allocated on first use, not at game start, and
  falls back to PSRAM when the SRAM heap cannot take it. SGDK puts a
  save-RAM declaration in every game it builds whether the game uses it or
  not, and its default asks for the whole `$200000-$20FFFF` window: 32 KB
  packed, against roughly 10 KB of SRAM heap left once the fixed buffers
  are up. Chip width comes from the type byte at `$1B2` alone — SGDK's
  header pairs an odd-byte type with an even start and an odd end, so the
  range parity is not a usable cross-check. See `port/gwsram.c`.
- VDP DMA reads cartridge space through `FETCH16ROM()`
  (`gwenesis_vdp_dma_m68k`), bypassing the bus, so a DMA sourced from save
  RAM would transfer ROM. No known game does this — save RAM is byte-wide
  and slow, which is exactly what DMA is not for. (DMA from a switched ROM
  bank is right: the page table sits under `FETCH16ROM()` itself.)
- VDP DMA is instantaneous; FIFO not emulated.
- YM2612 busy flag (status bit 7) not emulated; stereo panning compiled
  out (mono mix).

## Verification

`hosttest/` runs this exact core on Linux under AddressSanitizer, dumps
PPM frames and per-chip WAVs, and regenerates and diffs the LUT headers
and the dispatch headers (`build.sh check`).

`GEN_VERIFY_SHADOW=1` runs the core0 timer shadow (`port/gwsnd_shadow.c`)
in lockstep with the real chip, comparing every status read and aborting
on the first divergence. 3000 frames each of Thunder Force IV, Streets of
Rage 2, Gunstar Heroes, Sonic 1, Columns, Xeno Crisis and Sonic 3:
1,916,100 status reads, no divergence.

Read that total for what it is. It is not a property of the code but of
the run length, and it is dominated by one game: Thunder Force IV alone
polls 1,464,241 times (76%), Streets of Rage 2 and Gunstar Heroes about
200,000 each, and the rest are noise — Xeno Crisis manages 142 and Sonic 3
never reads the status register at all, so it verifies nothing here.
A game that does not poll cannot corroborate the shadow no matter how long
it runs. To confirm the check is not vacuous, suppress the shadow's timer-A
overflow bit (`sh.status |= 0x01` in `gwsnd_shadow_run`) and rerun Thunder
Force IV: it aborts after 460 reads with `shadow=00 chip=01`.

`GEN_FIRST_ROM=<rom> gen_host <rom2> …` runs one game, tears it down in
the firmware's exact order, then launches a second — the condition that
exposed the inter-game state bugs above. A second game's output must be
byte-identical to launching it alone; the fixes were confirmed by
reproducing the corruption with them disabled and then verifying a
4x4 warm-up/second-game matrix.
