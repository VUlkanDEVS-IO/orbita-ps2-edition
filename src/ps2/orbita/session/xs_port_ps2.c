/* Orbita cloud-session lock adapter for the PS2 Emotion Engine. */
#include "xs_port.h"\n#include <kernel.h>
static int g_xs_intr_state;
void xs_lock(void){CpuSuspendIntr(&g_xs_intr_state);}
void xs_unlock(void){CpuResumeIntr(g_xs_intr_state);}
