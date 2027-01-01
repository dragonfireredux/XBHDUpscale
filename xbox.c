#include <hal/video.h>
#include "xbox.h"

static U32 query(void *ctx, U32 opt) {
    ULONG value=~0UL;
    AvSendTVEncoderOption(ctx,opt,0,&value);
    return value;
}
static U32 read_gpu(void *ctx, U32 addr) { (void)ctx; return VIDEOREG(addr); }
static void write_gpu(void *ctx,U32 addr,U32 value) { (void)ctx; VIDEOREG(addr)=value; }
static U32 set_mode(void *ctx,U32 step,U32 mode,U32 pitch,U32 fb) {
    U32 next=AvSetDisplayMode(ctx,step,mode,0x12,pitch,fb);
    if (!next)
        for (int i=0; i<2000 && VIDEOREG(0x600800)!=fb; i++) KeStallExecutionProcessor(10);
    return next;
}
static void blank(void *ctx,int off) {
    AvSendTVEncoderOption(ctx,VIDEO_ENC_VIDEOENABLE,off,0);
}
static U32 crtc(UCHAR index) {
    VIDEOREG8(0x6013d4)=index;
    return VIDEOREG8(0x6013d5);
}
static U32 source_width(void *ctx) {
    (void)ctx;
    UCHAR saved=VIDEOREG8(0x6013d4);
    U32 width=(crtc(1)+1)*8;
    VIDEOREG8(0x6013d4)=saved;
    return width;
}
static U32 source_height(void *ctx) {
    (void)ctx;
    UCHAR saved=VIDEOREG8(0x6013d4);
    U32 y=crtc(0x12), ov=crtc(7), ext=crtc(0x25), scan=crtc(0x39);
    VIDEOREG8(0x6013d4)=saved;
    return scan==0xff ? 1+(y|((ov&2)<<7)|((ov&64)<<3)|((ext&2)<<9)) : 0;
}
const XupVideo xup_xbox={(void *)VIDEO_BASE,query,read_gpu,write_gpu,set_mode,blank,source_width,source_height};
