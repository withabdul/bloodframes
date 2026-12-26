#ifndef BF_RECORDER_H
#define BF_RECORDER_H
#include <stddef.h>
#include <stdint.h>
#include "../../script/vendor/quickjs/quickjs.h"

typedef struct BfRecorder BfRecorder;

BfRecorder *bfscript_recorder_of(JSContext *ctx);
int bfscript_ask_blood(JSContext *ctx, const char *payload);

BfRecorder *bfscript_recorder_open(JSContext *ctx, JSValueConst bf);
void bfscript_recorder_empty(BfRecorder *r);
void bfscript_recorder_close(BfRecorder *r);
size_t bfscript_recorder_size(const BfRecorder *r, uint32_t part);
void bfscript_recorder_copy(const BfRecorder *r, uint32_t part, uint8_t *out, size_t length);

uint64_t bfscript_still_make(BfRecorder *r, uint32_t width, uint32_t height, const uint8_t *pixels, size_t length);
void bfscript_still_hold(uint64_t still);
void bfscript_still_drop(uint64_t still);
uint64_t bfscript_still_size(uint64_t still);
void bfscript_still_copy(uint64_t still, uint8_t *out, size_t length);

#endif
