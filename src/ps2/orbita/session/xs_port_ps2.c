/* Orbita cloud-session lock adapter for the PS2 Emotion Engine. */
#include "xs_port.h"
#include <kernel.h>
static int g_xs_intr_state;
void xs_lock(void){g_xs_intr_state=DIntr();}
void xs_unlock(void){if(g_xs_intr_state)EIntr();}
