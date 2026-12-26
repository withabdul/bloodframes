#ifndef BFGPU_WEBGPU_H
#define BFGPU_WEBGPU_H
#include <stddef.h>
#include <stdint.h>
#include "../../script/vendor/quickjs/quickjs.h"

typedef struct BfGpuHost BfGpuHost;

BfGpuHost *bfgpu_host_of(JSContext *ctx);
uint64_t bfgpu_time_now(void);
void bfgpu_give_time(JSContext *ctx, uint64_t began);

BfGpuHost *bfgpu_open(JSContext *ctx, JSValueConst bf);
void bfgpu_stop(BfGpuHost *h);
void bfgpu_close(BfGpuHost *h);
uint64_t bfgpu_shoot(BfGpuHost *h, uint64_t node);
uint32_t bfgpu_settle(BfGpuHost *h);
uint64_t bfgpu_frame_bytes(BfGpuHost *h);
void bfgpu_release(uint64_t frame);
uint64_t bfgpu_frame_size(uint64_t frame);
void bfgpu_copy_frame(uint64_t frame, uint8_t *out, size_t length);

#endif
