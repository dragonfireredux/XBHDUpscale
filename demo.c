#include <hal/video.h>
#include <hal/debug.h>
#include <windows.h>
#include <string.h>
#include "xbox.h"
#include "card.h"

#ifdef XUP_GPU
#include <pbkit/pbkit.h>
#include "gpu.h"
#endif

static void hold(void) { for(;;) Sleep(1000); }

#ifdef XUP_GPU
static void stop(void) {
    pb_show_debug_screen();
    debugPrint("XBHDUpscale / GPU error. Restart to exit.\n");
    hold();
}

static void show(XupFrame f,int original,int ms) {
    XVideoFlushFB();
    pb_wait_for_vbl();
    pb_reset();
    pb_target_back_buffer();
    if(!xup_draw(f,original)) stop();
    DWORD start=GetTickCount();
    while(pb_busy() || pb_finished()) {
        if(GetTickCount()-start>3000) stop();
        Sleep(1);
    }
    pb_wait_for_vbl();
    Sleep(ms);
}

static void trial(U32 *p,XupFrame f,int *result) {
    chart(p,f);
    show(f,1,3000);
    for(f.wide=0;f.wide<2;f.wide++) {
        label(p,f,0);
        show(f,0,4500);
        result[f.wide]=XUP_APPLIED;
    }
}
#else
static U32 source[720*576];

static void show(int ms) {
    XVideoFlushFB();
    XVideoSetVideoEnable(TRUE);
    Sleep(ms);
    XVideoSetVideoEnable(FALSE);
}

static int native720(U32 fb) {
    U32 step=0;
    XVideoSetVideoEnable(FALSE);
    for(unsigned i=0;i<8;i++) {
        step=xup_xbox.set_mode(xup_xbox.ctx,step,0x880b0a02,5120,fb);
        if(!step) break;
    }
    return !step && xup_xbox.option(xup_xbox.ctx,13)==0x880b0a02 &&
           VIDEOREG(0x600800)==fb && VIDEOREG(0x680820)==1279 && VIDEOREG(0x680800)==719 &&
           xup_xbox.source_width(NULL)==1280 && xup_xbox.source_height(NULL)==720;
}

static void trial(U32 *p,XupFrame f,int *result) {
    XupState state={0};
    chart(source,f);
    page(p,1280,720);
    for(U32 y=0;y<f.height;y++)
        memcpy(p+(y+(720-f.height)/2)*1280+(1280-f.width)/2,source+y*f.width,f.width*4);
    show(3000);
    memcpy(p,source,f.width*f.height*4);
    XVideoFlushFB();
    for(f.wide=0;f.wide<2;f.wide++) {
        result[f.wide]=xup_configure(&state,&xup_xbox,f);
        if(result[f.wide]!=XUP_APPLIED) break;
        label(p,f,0);
        XVideoFlushFB();
        Sleep(4500);
    }
    f.wide=0;
    if(state.valid && xup_restore(&state,&xup_xbox,f)!=XUP_RESTORED) result[1]=XUP_FAILED;
    if(!native720(f.physical)) {
        xup_restore(&state,&xup_xbox,f);
        hold();
    }
}
#endif

static const char *status(int r,int wide) {
    if(r==XUP_APPLIED) return wide?"1280X720":"960X720";
    return r==XUP_RESTORED?"RESTORED":r==XUP_UNSUPPORTED?"UNSUPPORTED":r<0?"SKIPPED":"FAILED";
}

static void results(U32 *p,int *r) {
    page(p,1280,720);
    center(21,5,"XBHDUpscale");
    center(157,4,"1280 X 720   720P   60 HZ");
    text(160,277,3,"SOURCE");
    text(160,342,3,"NTSC 640X480");
    text(160,407,3,"PAL  720X576");
    for(int i=0;i<2;i++) {
        int x=560+i*321;
        text(x,277,3,i?"16:9":"4:3");
        text(x,342,3,status(r[i],i));
        text(x,407,3,status(r[i+2],i));
    }
#ifdef XUP_GPU
    center(520,3,"NV2A TEXTURE");
#endif
    center(642,3,"RESTART TO EXIT");
}

int main(void) {
    U32 caps=XVideoGetEncoderSettings();
    if(!xup_hd(caps) || xup_xbox.option(xup_xbox.ctx,16)>2) {
        if(XVideoSetMode(640,480,32,REFRESH_DEFAULT))
            debugPrint("XBHDUpscale / 60 Hz component with 480p and 720p enabled required.\n");
        hold();
    }
#ifdef XUP_GPU
    if(!XVideoSetMode(1280,720,32,60)) {
        if(XVideoSetMode(640,480,32,REFRESH_DEFAULT)) debugPrint("720p60 unavailable.\n");
        hold();
    }
    if(pb_init()) { debugPrint("GPU initialization failed.\n"); hold(); }
    U32 *p=MmAllocateContiguousMemoryEx(1280*720*4,0,0x03ffafff,4096,PAGE_READWRITE|PAGE_WRITECOMBINE);
    if(!p) stop();
    U32 fb=(U32)MmGetPhysicalAddress(p);
    XupFrame full={1280,1,fb,1280*720*4,720};
#else
    U32 *p=NULL;
    if(XVideoSetMode(1280,720,32,60)) p=(U32*)XVideoGetFB();
    else if((caps&0xff00)==0x300)
        p=MmAllocateContiguousMemoryEx(1280*720*4,0,0x03ffffff,4096,PAGE_READWRITE|PAGE_WRITECOMBINE);
    U32 fb=p?(U32)MmGetPhysicalAddress(p):0;
    if(!fb || fb>0x04000000-1280*720*4 || !native720(fb)) {
        XVideoSetVideoEnable(TRUE);
        hold();
    }
#endif
    int r[]={-1,-1,-1,-1};
    intro(p);
#ifdef XUP_GPU
    show(full,1,3500);
#else
    show(3500);
#endif
    trial(p,(XupFrame){640,0,fb,1280*720*4,480},r);
    trial(p,(XupFrame){720,0,fb,1280*720*4,576},r+2);
    results(p,r);
#ifdef XUP_GPU
    show(full,1,0);
#else
    XVideoFlushFB();
    XVideoSetVideoEnable(TRUE);
#endif
    hold();
}
