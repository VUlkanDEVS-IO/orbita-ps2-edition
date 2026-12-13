/*
 * Native PS2SDK -> Orbita gamepad adapter.
 * Packet field order/bit assignments are ported from:
 * app/h264play/source/webrtc/xc_proto.c (Orbita, GPL-3.0).
 */
#include "orbita_input.h"
#include <string.h>

static uint8_t *put_u16le(uint8_t *p, uint16_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); return p+2;
}
static uint8_t *put_u32le(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8);
    p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24); return p+4;
}
static uint8_t *put_f64le(uint8_t *p, double d) {
    uint64_t v; int i; memcpy(&v,&d,sizeof(v));
    for(i=0;i<8;i++) p[i]=(uint8_t)(v>>(8*i));
    return p+8;
}
static int16_t axis(float v) {
    float n=v*32767.0f;
    if(n>32767.0f)n=32767.0f;
    if(n< -32767.0f)n= -32767.0f;
    return (int16_t)n;
}
static uint16_t trigger(float v) {
    float n=v*65535.0f;
    if(n<0)n=0; if(n>65535)n=65535;
    return (uint16_t)n;
}
static float stick(unsigned char v, int invert) {
    float n=((float)v-128.0f)/127.0f;
    if(n>1)n=1; if(n< -1)n= -1;
    return invert ? -n : n;
}
size_t orbita_input_update(orbita_input_state_t *s,
                           const struct padButtonStatus *p,
                           double elapsed_ms) {
    uint16_t b, mask=0;
    float lx,ly,rx,ry,lt,rt;
    uint8_t *o;
    if(!s || !p) return 0;
    /* libpad's button bits are active-low. */
    b=(uint16_t)(~p->btns);
    /* Standard DualShock mapping to Xbox labels used by Orbita. */
    if(b&PAD_CROSS)    mask|=16;       /* A */
    if(b&PAD_CIRCLE)   mask|=32;       /* B */
    if(b&PAD_SQUARE)   mask|=64;       /* X */
    if(b&PAD_TRIANGLE) mask|=128;      /* Y */
    if(b&PAD_UP)       mask|=256;
    if(b&PAD_DOWN)     mask|=512;
    if(b&PAD_LEFT)     mask|=1024;
    if(b&PAD_RIGHT)    mask|=2048;
    if(b&PAD_L1)       mask|=4096;
    if(b&PAD_R1)       mask|=8192;
    if(b&PAD_L3)       mask|=16384;
    if(b&PAD_R3)       mask|=32768;
    if(b&PAD_START)    mask|=4;        /* Menu */
    if(b&PAD_SELECT)   mask|=8;        /* View */
    /* Digital-only pads report zeroes for all stick bytes. Treat that as
       centered instead of interpreting it as full negative deflection. */
    if(p->ljoy_h==0 && p->ljoy_v==0 && p->rjoy_h==0 && p->rjoy_v==0) {
        lx=ly=rx=ry=0.0f;
    } else {
        lx=stick(p->ljoy_h,0);
        ly=stick(p->ljoy_v,0);
        rx=stick(p->rjoy_h,0);
        ry=stick(p->rjoy_v,0);
    }
    /* Use pressure values when the DS2 is in pressure mode; otherwise
       preserve the digital L2/R2 state. */
    lt=p->l2_p?(float)p->l2_p/255.0f:((b&PAD_L2)?1.0f:0.0f);
    rt=p->r2_p?(float)p->r2_p/255.0f:((b&PAD_R2)?1.0f:0.0f);
    o=s->last_packet;
    o=put_u16le(o,2);                  /* REPORT_GAMEPAD */
    o=put_u32le(o,++s->sequence);
    o=put_f64le(o,elapsed_ms);
    *o++=1; *o++=0;                    /* one frame, controller index 0 */
    o=put_u16le(o,mask);
    o=put_u16le(o,(uint16_t)axis(lx));
    o=put_u16le(o,(uint16_t)axis(-ly));
    o=put_u16le(o,(uint16_t)axis(rx));
    o=put_u16le(o,(uint16_t)axis(-ry));
    o=put_u16le(o,trigger(lt));
    o=put_u16le(o,trigger(rt));
    /* PhysicalPhysicality: same button/axis bit map as Orbita. */
    {
        uint32_t physical=0;
        if(b&PAD_UP)physical|=1u;
        if(b&PAD_DOWN)physical|=2u;
        if(b&PAD_LEFT)physical|=4u;
        if(b&PAD_RIGHT)physical|=8u;
        if(b&PAD_START)physical|=16u;
        if(b&PAD_SELECT)physical|=32u;
        if(b&PAD_L3)physical|=64u;
        if(b&PAD_R3)physical|=128u;
        if(b&PAD_L1)physical|=256u;
        if(b&PAD_R1)physical|=512u;
        if(b&PAD_CROSS)physical|=4096u;
        if(b&PAD_CIRCLE)physical|=8192u;
        if(b&PAD_SQUARE)physical|=16384u;
        if(b&PAD_TRIANGLE)physical|=32768u;
        if(lt>0)physical|=65536u;
        if(rt>0)physical|=131072u;
        if(lx!=0||ly!=0)physical|=262144u|524288u;
        if(rx!=0||ry!=0)physical|=1048576u|2097152u;
        o=put_u32le(o,physical);
    }
    o=put_u32le(o,0);                  /* VirtualPhysicality */
    return (size_t)(o-s->last_packet);
}
