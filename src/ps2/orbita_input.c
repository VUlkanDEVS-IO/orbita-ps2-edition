/*
 * Native PS2SDK DualShock 2 -> Orbita xCloud GamepadFrame adapter.
 * Packet encoding is delegated to the original portable Orbita serializer
 * (source/webrtc/xc_proto.c), so the 38-byte little-endian wire layout is exact.
 */
#include "orbita_input.h"
#include <string.h>

static float stick(unsigned char v,int invert){
    float n=((float)v-128.0f)/127.0f;
    if(n>1.0f)n=1.0f;
    if(n< -1.0f)n= -1.0f;
    return invert?-n:n;
}
static float pressure(unsigned char v,unsigned short buttons,unsigned short mask){
    if(v)return (float)v/255.0f;
    return (buttons&mask)?1.0f:0.0f;
}
int orbita_input_make_frame(const struct padButtonStatus *p, xcp_gamepad_t *f){
    unsigned short b;
    if(!p||!f)return -1;
    memset(f,0,sizeof(*f));
    b=(unsigned short)(~p->btns);
    f->index=0;
    f->menu=(b&PAD_START)!=0;
    f->view=(b&PAD_SELECT)!=0;
    f->a=(b&PAD_CROSS)!=0;
    f->b=(b&PAD_CIRCLE)!=0;
    f->x=(b&PAD_SQUARE)!=0;
    f->y=(b&PAD_TRIANGLE)!=0;
    f->dpad_up=(b&PAD_UP)!=0;
    f->dpad_down=(b&PAD_DOWN)!=0;
    f->dpad_left=(b&PAD_LEFT)!=0;
    f->dpad_right=(b&PAD_RIGHT)!=0;
    f->left_shoulder=(b&PAD_L1)!=0;
    f->right_shoulder=(b&PAD_R1)!=0;
    f->left_thumb=(b&PAD_L3)!=0;
    f->right_thumb=(b&PAD_R3)!=0;
    if(p->ljoy_h==0&&p->ljoy_v==0&&p->rjoy_h==0&&p->rjoy_v==0){
        f->left_x=f->left_y=f->right_x=f->right_y=0.0f;
    }else{
        f->left_x=stick(p->ljoy_h,0);f->left_y=stick(p->ljoy_v,1);
        f->right_x=stick(p->rjoy_h,0);f->right_y=stick(p->rjoy_v,1);
    }
    f->left_trigger=pressure(p->l2_p,b,PAD_L2);
    f->right_trigger=pressure(p->r2_p,b,PAD_R2);
    return 0;
}
size_t orbita_input_update(orbita_input_state_t *s,
                           const struct padButtonStatus *p,
                           double elapsed_ms){
    xcp_gamepad_t f;
    if(!s||!p||orbita_input_make_frame(p,&f)!=0)return 0;
    return xcp_gamepad_packet(&s->serializer,&f,elapsed_ms,s->last_packet);
}
