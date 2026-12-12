/*
 * DARKZ — PS2 XUI presentation layer.
 *
 * The home-screen hierarchy, focus behavior and row/hero concept are adapted
 * from Orbita's GPL-3.0 XUI documented at:
 * https://github.com/Ruanzinh/orbita
 * Original author: Sergio Lima / sergiolimasks.
 *
 * This is a native PlayStation 2 GSKit renderer; the Xbox 360/Xenos framebuffer
 * backend is not used.
 */
#ifndef DARKZ_XUI_PS2_H
#define DARKZ_XUI_PS2_H

#include <gsKit.h>
#include <gsToolkit.h>

void darkz_xui_init(GSGLOBAL *gs);
void darkz_xui_home(GSGLOBAL *gs, GSFONTM *font, int selected, int network_ready);

#endif
