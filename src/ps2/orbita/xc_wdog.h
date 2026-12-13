#ifndef ORBITA_PS2_XC_WDOG_H
#define ORBITA_PS2_XC_WDOG_H
/* PS2 edition: upstream's Xenon per-hardware-thread watchdog is not applicable.
   Keep catalog worker instrumentation calls source-compatible until a PS2
   watchdog is implemented. */
static inline void xwd_beat(const char *label) {(void)label;}
static inline void xwd_observe(void) {}
#endif
