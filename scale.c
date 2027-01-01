#include "scale.h"

enum { CAPS=6, CURRENT=13, ENCODER=16, FB=0x600800, VEND=0x680800, VTOTAL=0x680804,
       HEND=0x680820, HTOTAL=0x680824, RIGHT=0x680838, REQUIRED=1280*720*4 };
typedef struct { U32 addr, value; } Field;
#ifdef XUP_LIMITED
enum { limited=1 };
#else
enum { limited=0 };
#endif

int xup_hd(U32 caps) {
    U32 region=caps&0xff00;
    return (caps&0xa00ff)==0xa0004 &&
           (region==0x100 || region==0x200 || (region==0x300 && (caps&0x400000)));
}
static int supported(const XupVideo *v, XupFrame f) {
    if (!v || !v->option || !v->read || !v->write || !v->set_mode || !v->blank || !v->source_width ||
        !v->source_height || (f.height && f.height!=480 && f.height!=576) ||
        (f.width!=640 && f.width!=720) || f.wide>1 || !f.physical || (f.physical&63) ||
        f.capacity<REQUIRED || f.physical>0x04000000u-REQUIRED) return 0;
    return xup_hd(v->option(v->ctx,CAPS));
}
static int set(const XupVideo *v, XupFrame f, U32 mode) {
    U32 step=0;
    for (int i=0; i<8; i++) {
        step=v->set_mode(v->ctx,step,mode,f.width*4,f.physical);
        if (!step) return v->option(v->ctx,CURRENT)==mode;
    }
    return 0;
}
static int geometry(const XupVideo *v, U32 src, U32 lines, U32 width, U32 height) {
    return v->source_width(v->ctx)==src && v->source_height(v->ctx)==lines &&
           v->read(v->ctx,HEND)==width-1 &&
           v->read(v->ctx,VEND)==height-1;
}
static int raster(const XupVideo *v, XupFrame f) {
    U32 h=v->read(v->ctx,HTOTAL), t=v->read(v->ctx,VTOTAL);
    return geometry(v,f.width,f.height ? f.height : 480,1280,720) && ((h==1649 && t==749) || (limited && !h && !t));
}
static int matches(const XupVideo *v, const Field *p, unsigned count) {
    for (unsigned i=0; i<count; i++) {
        U32 got=v->read(v->ctx,p[i].addr);
        if (got!=p[i].value && !(limited && !got && p[i].addr!=RIGHT)) return 0;
    }
    return 1;
}
static XupResult recover(const XupVideo *v, XupFrame f, U32 chip) {
    U32 native=f.width==640 ? 0x88070701u : 0x88080801u;
    int ok=set(v,f,native) && geometry(v,f.width,480,chip==2 ? f.width : 720,480) &&
           v->read(v->ctx,FB)==f.physical;
    v->blank(v->ctx,0);
    return ok ? XUP_RESTORED : XUP_FAILED;
}
XupResult xup_restore(XupState *s, const XupVideo *v, XupFrame f) {
    if (!s) return XUP_UNSUPPORTED;
    s->valid=0;
    if (!supported(v,f)) return XUP_UNSUPPORTED;
    U32 chip=v->option(v->ctx,ENCODER);
    if (chip>2) return XUP_UNSUPPORTED;
    v->blank(v->ctx,1);
    return recover(v,f,chip);
}
XupResult xup_configure(XupState *s, const XupVideo *v, XupFrame f) {
    if (!s) return XUP_UNSUPPORTED;
    U32 chip=supported(v,f) ? v->option(v->ctx,ENCODER) : 3;
    if (chip>2) { s->valid=0; return XUP_UNSUPPORTED; }
    int pal=f.height==576;
    U32 target=(pal?0x880b0502u:0x880b0702u)+(f.width==720?0x100u:0);
    const Field plan[]={
        {0x680898,f.wide ? 0x10000000u : (f.width==640 ? 0x0aaa6000u : 0x0bfe6000u)},
        {0x68089c,pal?0x0d100000u:0x10000000u}, {0x680814,pal?16u:8u}, {0x680834,f.wide ? 0u : 160u},
        {RIGHT,f.wide ? 1279u : 1119u}, {0x680848,0x10103011u},
        {0x680880,(f.wide ? 0x21101111u : 0x21101115u) | (pal?0x40u:0)}
    };
    const unsigned n=sizeof(plan)/sizeof(*plan);
    int current=v->option(v->ctx,CURRENT)==target;
    int lost=current && !raster(v,f);
    int bound=current && !lost && s->valid && s->mode==target && s->encoder==chip &&
              s->fb==f.physical && v->read(v->ctx,FB)==f.physical;
    if (bound && s->wide==f.wide && matches(v,plan,n))
        return limited ? XUP_LIMITED_REUSED : XUP_REUSED;
    s->valid=0;
    v->blank(v->ctx,1);
    if (lost || (!bound && !set(v,f,target)) || !raster(v,f) || v->read(v->ctx,FB)!=f.physical)
        return recover(v,f,chip);
    for (unsigned i=0;i<n;i++)
        if ((limited && plan[i].addr!=RIGHT) || v->read(v->ctx,plan[i].addr)!=plan[i].value)
            v->write(v->ctx,plan[i].addr,plan[i].value);
    if (!matches(v,plan,n) || !raster(v,f) || v->read(v->ctx,FB)!=f.physical ||
        v->option(v->ctx,CURRENT)!=target) return recover(v,f,chip);
    v->blank(v->ctx,0);
    *s=(XupState){1,target,f.physical,chip,f.wide};
    return limited ? XUP_LIMITED_APPLIED : XUP_APPLIED;
}
