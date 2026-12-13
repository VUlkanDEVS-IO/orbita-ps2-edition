/* Orbita cloud-session lock adapter for the PS2 Emotion Engine. */
#include "xs_port.h"
static volatile int g_xs_lock;
void xs_lock(void){while(__sync_lock_test_and_set(&g_xs_lock,1)){}}
void xs_unlock(void){__sync_lock_release(&g_xs_lock);}
