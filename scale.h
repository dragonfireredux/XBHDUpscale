#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef uint32_t U32;
typedef enum { XUP_APPLIED, XUP_REUSED, XUP_UNSUPPORTED, XUP_RESTORED, XUP_FAILED,
               XUP_LIMITED_APPLIED, XUP_LIMITED_REUSED } XupResult;
typedef struct { U32 width, wide, physical, capacity, height; } XupFrame;
typedef struct { U32 valid, mode, fb, encoder, wide; } XupState;
typedef struct {
    void *ctx;
    U32 (*option)(void *, U32);
    U32 (*read)(void *, U32);
    void (*write)(void *, U32, U32);
    U32 (*set_mode)(void *, U32 step, U32 mode, U32 pitch, U32 physical);
    void (*blank)(void *, int);
    U32 (*source_width)(void *);
    U32 (*source_height)(void *);
} XupVideo;
int xup_hd(U32 caps);
XupResult xup_configure(XupState *, const XupVideo *, XupFrame);
XupResult xup_restore(XupState *, const XupVideo *, XupFrame);
#ifdef __cplusplus
}
#endif
