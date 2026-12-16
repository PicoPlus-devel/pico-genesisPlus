/*
port/gwperf.h — where core0's time goes in a frame (diagnostics, off by default).

Built with -DGWCD_PERF=1 (EXTRA_CMAKE_ARGS=-DGWCD_PERF=1 ./bld.sh ...), the
frame loop and the Sega CD scheduler mark what core0 is doing: the main
68000, the sub 68000, the CD events (drive, CDC, graphics chip, DMA), the
sub-CPU scheduler around them, the Z80, VDP rendering, the sound hooks, the
Sega CD's frame end (PCM, disc) and the pacing waits. Each mark charges the
cycles since the previous one to the slot that was running, so the time is
exclusive: a sub-CPU run started from inside a main-CPU memory access counts
as sub CPU, not as main CPU. The SELECT+DOWN perf line then prints the
average per frame (main.cpp, printPerfSplit), with the XIP cache's hit rate.

The DWT cycle counter of core0 does the timing; reading it is one load.
The marks cost a few cycles each, a few thousand times per frame (about 1%
of a frame), which is why they are not built by default. Everywhere else,
the host harness included, every macro is empty.
*/
#ifndef GWENESIS_PORT_GWPERF_H
#define GWENESIS_PORT_GWPERF_H

#ifndef GWCD_PERF
#define GWCD_PERF 0
#endif

enum gwperf_slot {
    GWPERF_OTHER,  /* frame loop glue, anything not marked */
    GWPERF_M68K,   /* main 68000 */
    GWPERF_S68K,   /* sub 68000 */
    GWPERF_SYNC,   /* Sega CD scheduler: pcd_sync_s68k outside the two below */
    GWPERF_CDEV,   /* Sega CD events: drive, CDC, graphics chip, DMA */
    GWPERF_Z80,
    GWPERF_VDP,    /* line rendering */
    GWPERF_SND,    /* sound hooks: line tick, frame end */
    GWPERF_FEND,   /* Sega CD frame end: PCM render, disc */
    GWPERF_PACE,   /* waiting in the sub-frame pacer */
    GWPERF_SLOTS
};

#if GWCD_PERF && !(defined(GWENESIS_HOST) && GWENESIS_HOST != 0)

#include <stdint.h>

/* The Cortex-M33 DWT cycle counter (DWT_CYCCNT), by address: the SDK's
   m33 header cannot be included after the 68000 core's "#define uint". */
#define GWPERF_CYCCNT (*(volatile uint32_t *)0xE0001004u)

#ifdef __cplusplus
extern "C" {
#endif

struct gwperf_t {
    uint32_t last;                 /* DWT count at the last mark */
    int sp;                        /* stack[sp] is the running slot */
    uint8_t stack[8];
    uint32_t cyc[GWPERF_SLOTS];    /* cycles per slot since the last take */
    uint32_t s68k_runs;            /* sub-CPU runs started */
};
extern struct gwperf_t gwperf;

static inline void gwperf_charge(void)
{
    uint32_t now = GWPERF_CYCCNT;
    gwperf.cyc[gwperf.stack[gwperf.sp]] += now - gwperf.last;
    gwperf.last = now;
}

static inline void gwperf_begin(int slot)
{
    gwperf_charge();
    if (gwperf.sp < (int)sizeof(gwperf.stack) - 1)
        gwperf.stack[++gwperf.sp] = (uint8_t)slot;
}

static inline void gwperf_end(void)
{
    gwperf_charge();
    if (gwperf.sp > 0)
        gwperf.sp--;
}

#ifdef __cplusplus
}
#endif

/* Around one emulated frame: the time between frames (pacing to the frame
   end, input, the menu) is not charged to anything. */
static inline void gwperf_frame_start(void)
{
    gwperf.sp = 0;
    gwperf.last = GWPERF_CYCCNT;
}

#define GWPERF_BEGIN(slot) gwperf_begin(slot)
#define GWPERF_END() gwperf_end()
#define GWPERF_COUNT_S68K_RUN() (gwperf.s68k_runs++)
#define GWPERF_FRAME_START() gwperf_frame_start()
#define GWPERF_FRAME_END() gwperf_charge()

#else

#define GWPERF_BEGIN(slot) ((void)0)
#define GWPERF_END() ((void)0)
#define GWPERF_COUNT_S68K_RUN() ((void)0)
#define GWPERF_FRAME_START() ((void)0)
#define GWPERF_FRAME_END() ((void)0)

#endif

#endif /* GWENESIS_PORT_GWPERF_H */
