#include <pbkit/pbkit.h>
#include "gpu.h"

int xup_draw(XupFrame f,int original) {
    U32 w=f.width,h=f.height;
    if(!h) h=480;
    if(!((w==640 || w==720) && (h==480 || h==576)) && !(original && w==1280 && h==720)) return 0;
    if(f.wide>1 || !f.physical || (f.physical&63) || f.capacity<w*h*4 || f.physical>0x4000000-w*h*4 ||
       pb_back_buffer_width()!=1280 || pb_back_buffer_height()!=720 || pb_back_buffer_pitch()!=5120) return 0;
    U32 dw=original?w:f.wide?1280:960,dh=original?h:720;
    if(dw<1280 || dh<720) pb_fill(0,0,1280,720,0xff000000);
    U32 *p=pb_begin();
    p=pb_push1(p,NV097_SET_TRANSFORM_PROGRAM_START,0);
    p=pb_push1(p,NV097_SET_TRANSFORM_EXECUTION_MODE,6);
    p=pb_push1(p,NV097_SET_TRANSFORM_PROGRAM_CXT_WRITE_EN,0);
    p=pb_push1(p,NV097_SET_TRANSFORM_PROGRAM_LOAD,0);
    p=pb_push4(p,NV097_SET_TRANSFORM_PROGRAM,0,0x0020001b,0x0836106c,0x2070f800);
    p=pb_push4(p,NV097_SET_TRANSFORM_PROGRAM,0,0x0020121b,0x0836106c,0x2070f849);
    p=pb_push1(p,NV097_SET_CULL_FACE_ENABLE,0);
    p=pb_push1(p,NV097_SET_DEPTH_TEST_ENABLE,0);
    p=pb_push1(p,NV097_SET_STENCIL_TEST_ENABLE,0);
    p=pb_push1(p,NV097_SET_BLEND_ENABLE,0);
    p=pb_push1(p,NV097_SET_SHADER_STAGE_PROGRAM,1);
    p=pb_push1(p,NV097_SET_COMBINER_CONTROL,1);
    p=pb_push1(p,NV097_SET_COMBINER_COLOR_ICW,0);
    p=pb_push1(p,NV097_SET_COMBINER_ALPHA_ICW,0);
    p=pb_push1(p,NV097_SET_COMBINER_COLOR_OCW,0);
    p=pb_push1(p,NV097_SET_COMBINER_ALPHA_OCW,0);
    p=pb_push2(p,NV097_SET_COMBINER_SPECULAR_FOG_CW0,8,0x1800);
    p=pb_push4(p,NV097_SET_TEXTURE_OFFSET,f.physical,0x1122a,0x30303,0x4003ffc0);
    p=pb_push1(p,NV097_SET_TEXTURE_CONTROL1,w<<18);
    p=pb_push1(p,NV097_SET_TEXTURE_FILTER,0x01014000);
    p=pb_push1(p,NV097_SET_TEXTURE_IMAGE_RECT,(w<<16)|h);
    for(int i=1;i<4;i++) p=pb_push1(p,NV097_SET_TEXTURE_CONTROL0+64*i,0x3ffc0);
    p=pb_push1(p,NV097_SET_BEGIN_END,NV097_SET_BEGIN_END_OP_TRIANGLE_STRIP);
    for(int i=0;i<4;i++) {
        p=pb_push4f(p,NV097_SET_TEXCOORD0_4F,i&1?w:0,i&2?h:0,0,1);
        p=pb_push4f(p,NV097_SET_VERTEX4F,(1280-dw)/2+(i&1?dw:0),(720-dh)/2+(i&2?dh:0),0,1);
    }
    p=pb_push1(p,NV097_SET_BEGIN_END,0);
    pb_end(p);
    return 1;
}
