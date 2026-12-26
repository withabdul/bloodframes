#ifndef BFGL_WEBGL_H
#define BFGL_WEBGL_H
#include <stddef.h>
#include <stdint.h>
#include "../../script/vendor/quickjs/quickjs.h"

typedef struct BfGlHost BfGlHost;

BfGlHost *bfgl_host_of(JSContext *ctx);

BfGlHost *bfgl_open(JSContext *ctx, JSValueConst bf);
void bfgl_close(BfGlHost *h);
void bfgl_rest(BfGlHost *h);
uint64_t bfgl_shoot(BfGlHost *h, uint64_t node);
uint32_t bfgl_settle(BfGlHost *h);
uint64_t bfgl_frame_bytes(BfGlHost *h);
void bfgl_release(BfGlHost *h, uint64_t frame);

#endif
