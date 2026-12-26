#include "webgpu.h"
#include "lane.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
enum { MOST_CANVASES = 16, LARGEST_SIDE = 8192, MOST_PIXELS = 16777216, MOST_IDS = 1 << 20, MOST_DEPTH = 3 };
static const size_t MOST_CELLS = 1u << 26;

typedef struct { uint64_t node; uint32_t texture; int width, height, opaque, touched; GpuFrame *last; } Canvas;
typedef struct { BfGpuHost *host; uint32_t id; } Token;

struct BfGpuHost {
    JSContext *ctx;
    JSClassID token_class;
    Lane *lane;
    Canvas canvases[MOST_CANVASES];
    int canvas_count, pending;
    GpuFrame *frames;
    uint32_t next_id, *dead, *spare;
    size_t dead_count, dead_room, spare_count, spare_room;
};

typedef struct { Cell *cells; size_t count, room; uint64_t bytes; int failed; } Cells;

static int wait_for(BfGpuHost *h, uint64_t serial) {
    uint64_t began = bfgpu_time_now();
    int ok = lane_wait(h->lane, serial);
    if (!ok) bfgpu_give_time(h->ctx, began);
    return ok;
}

static int push_id(uint32_t **list, size_t *count, size_t *room, uint32_t id) {
    if (*count == *room) {
        size_t more = *room ? *room * 2 : 256;
        uint32_t *grown = realloc(*list, more * sizeof *grown);
        if (!grown) return 0;
        *list = grown;
        *room = more;
    }
    (*list)[(*count)++] = id;
    return 1;
}

static void free_token(JSRuntime *rt, JSValueConst v) {
    Token *token = JS_GetAnyOpaque(v, &(JSClassID){0});
    if (!token) return;
    push_id(&token->host->dead, &token->host->dead_count, &token->host->dead_room, token->id);
    js_free_rt(rt, token);
}

static JSValue make_token(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfGpuHost *h = bfgpu_host_of(ctx);
    if (!h->spare_count && h->next_id >= MOST_IDS) return JS_ThrowRangeError(ctx, "the film makes too many WebGPU objects");
    Token *token = js_malloc_rt(JS_GetRuntime(ctx), sizeof *token);
    if (!token) return JS_ThrowOutOfMemory(ctx);
    token->host = h;
    token->id = h->spare_count ? h->spare[--h->spare_count] : h->next_id++;
    JSValue out = JS_NewObjectClass(ctx, h->token_class);
    if (JS_IsException(out)) {
        js_free_rt(JS_GetRuntime(ctx), token);
        return out;
    }
    JS_SetOpaque(out, token);
    JS_DefinePropertyValueStr(ctx, out, "id", JS_NewInt64(ctx, token->id), 0);
    return out;
}

static Cell *new_cell(Cells *c) {
    static Cell waste;
    if (c->count == c->room) {
        size_t room = c->room ? c->room * 2 : 256;
        Cell *more = room <= MOST_CELLS ? realloc(c->cells, room * sizeof *more) : NULL;
        if (!more) {
            c->failed = 1;
            return &waste;
        }
        c->cells = more;
        c->room = room;
    }
    Cell *cell = &c->cells[c->count++];
    *cell = (Cell){0};
    return cell;
}

static Blob *copy_blob(const void *data, size_t size) {
    Blob *b = malloc(sizeof *b + size + 1);
    if (!b) return NULL;
    b->size = size;
    if (size) memcpy(b->data, data, size);
    b->data[size] = 0;
    return b;
}

static void replace_lone_surrogates(Blob *b) {
    for (size_t i = 0; i + 2 < b->size; i++)
        if (b->data[i] == 0xED && b->data[i + 1] >= 0xA0) memcpy(b->data + i, "\xEF\xBF\xBD", 3);
}

static void add_value(JSContext *ctx, Cells *c, JSValueConst v, int depth) {
    if (c->failed) return;
    if (JS_IsArray(v)) {
        int64_t length = 0;
        if (depth >= MOST_DEPTH || JS_GetLength(ctx, v, &length)) {
            c->failed = 1;
            return;
        }
        size_t head = depth ? 0 : c->count;
        if (!depth) new_cell(c);
        for (int64_t i = 0; i < length && !c->failed; i++) {
            JSValue each = JS_GetPropertyInt64(ctx, v, i);
            if (JS_IsNumber(each)) JS_ToFloat64(ctx, &new_cell(c)->n, each);
            else add_value(ctx, c, each, depth + 1);
            JS_FreeValue(ctx, each);
        }
        if (!depth && !c->failed) c->cells[head].n = (double)(c->count - head - 1);
        return;
    }
    Cell *cell = new_cell(c);
    if (JS_IsNumber(v)) JS_ToFloat64(ctx, &cell->n, v);
    else if (JS_IsBool(v)) cell->n = JS_VALUE_GET_BOOL(v);
    else if (JS_IsString(v)) {
        size_t size;
        const char *text = JS_ToCStringLen(ctx, &size, v);
        cell->blob = text ? copy_blob(text, size) : NULL;
        if (text) JS_FreeCString(ctx, text);
        if (cell->blob) {
            replace_lone_surrogates(cell->blob);
            c->bytes += size;
        } else c->failed = 1;
    } else if (JS_IsArrayBuffer(v)) {
        size_t size;
        uint8_t *data = JS_GetArrayBuffer(ctx, &size, v);
        cell->blob = data || !size ? copy_blob(data, size) : NULL;
        if (cell->blob) c->bytes += size;
        else c->failed = 1;
    } else cell->n = NAN;
}

static uint64_t post_cells(BfGpuHost *h, Cells *c) {
    for (size_t i = 0; i < h->dead_count && !c->failed; i++) {
        Cell *cell = new_cell(c);
        cell->n = 2;
        new_cell(c)->n = 1;
        new_cell(c)->n = h->dead[i];
        if (!c->failed) push_id(&h->spare, &h->spare_count, &h->spare_room, h->dead[i]);
    }
    h->dead_count = 0;
    if (c->failed) {
        lane_free_cells(c->cells, c->count);
        return 0;
    }
    return lane_post(h->lane, (Work){.kind = RUN_BATCH, .cells = c->cells, .count = c->count, .bytes = c->bytes + c->count * sizeof(Cell)});
}

static JSValue events_of(BfGpuHost *h) {
    JSContext *ctx = h->ctx;
    JSValue out = JS_NewArray(ctx);
    uint32_t at = 0;
    for (Event *e = lane_events(h->lane); e;) {
        JSValue row = JS_NewArray(ctx);
        JS_SetPropertyUint32(ctx, row, 0, JS_NewInt32(ctx, e->kind));
        JS_SetPropertyUint32(ctx, row, 1, JS_NewFloat64(ctx, e->a));
        JS_SetPropertyUint32(ctx, row, 2, JS_NewFloat64(ctx, e->b));
        JS_SetPropertyUint32(ctx, row, 3, JS_NewStringLen(ctx, e->text, e->size));
        JS_SetPropertyUint32(ctx, row, 4, JS_NewFloat64(ctx, e->mark));
        JS_SetPropertyUint32(ctx, out, at++, row);
        Event *next = e->next;
        free(e);
        e = next;
    }
    return out;
}

static JSValue run(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfGpuHost *h = bfgpu_host_of(ctx);
    if (!h->lane) return JS_NewArray(ctx);
    Cells c = {0};
    int64_t count = 0;
    int waits = JS_ToBool(ctx, argv[1]) > 0;
    if (JS_GetLength(ctx, argv[0], &count)) return JS_EXCEPTION;
    for (int64_t i = 0; i < count && !c.failed; i++) {
        JSValue each = JS_GetPropertyInt64(ctx, argv[0], i);
        if (JS_IsArray(each)) add_value(ctx, &c, each, 0);
        JS_FreeValue(ctx, each);
    }
    int failed = c.failed;
    uint64_t serial = post_cells(h, &c);
    if (waits && serial) wait_for(h, serial);
    if (failed) return JS_ThrowOutOfMemory(ctx);
    return waits || lane_is_dead(h->lane) ? events_of(h) : JS_NULL;
}

static JSValue start(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfGpuHost *h = bfgpu_host_of(ctx);
    char message[2600] = "WebGPU has no memory";
    int slow = JS_ToBool(ctx, argv[0]) > 0;
    if (!h->lane) h->lane = lane_open(message, sizeof message);
    if (!h->lane) return JS_ThrowPlainError(ctx, "%s", message);
    uint64_t serial = lane_post(h->lane, (Work){.kind = RUN_OPEN, .slow = slow});
    if (serial) wait_for(h, serial);
    return events_of(h);
}

static JSValue read_bytes(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfGpuHost *h = bfgpu_host_of(ctx);
    uint32_t id;
    int64_t from, size;
    if (JS_ToUint32(ctx, &id, argv[0]) || JS_ToInt64(ctx, &from, argv[1]) || JS_ToInt64(ctx, &size, argv[2])) return JS_EXCEPTION;
    if (!h->lane || from < 0 || size <= 0 || size > 1073741824) return JS_NULL;
    uint8_t *out = calloc(1, (size_t)size);
    if (!out) return JS_ThrowOutOfMemory(ctx);
    uint64_t serial = lane_post(h->lane, (Work){.kind = RUN_READ, .thing = id, .from = (uint64_t)from, .size = (uint64_t)size, .out = out});
    if (!serial || !wait_for(h, serial)) return JS_NULL;
    JSValue made = JS_NewArrayBufferCopy(ctx, out, (size_t)size);
    free(out);
    return made;
}

static GpuFrame *take_frame(BfGpuHost *h, int width, int height) {
    GpuFrame *found = NULL;
    for (GpuFrame **at = &h->frames; *at;) {
        GpuFrame *f = *at;
        if (f->refs || f->busy) at = &f->next;
        else if (!found && f->width == width && f->height == height) {
            found = f;
            at = &f->next;
        } else {
            int wanted = 0;
            for (int i = 0; i < h->canvas_count; i++) wanted |= h->canvases[i].width == f->width && h->canvases[i].height == f->height;
            if (wanted) {
                at = &f->next;
                continue;
            }
            *at = f->next;
            free(f->pixels);
            free(f);
        }
    }
    if (!found) {
        found = calloc(1, sizeof *found);
        if (!found) return NULL;
        found->pixels = malloc((size_t)width * (size_t)height * 4);
        if (!found->pixels) {
            free(found);
            return NULL;
        }
        found->width = width;
        found->height = height;
        found->next = h->frames;
        h->frames = found;
    }
    found->refs = 1;
    return found;
}

static int size_is_good(int64_t w, int64_t h) { return w > 0 && h > 0 && w <= LARGEST_SIDE && h <= LARGEST_SIDE && w * h <= MOST_PIXELS; }

static GpuFrame *shoot_texture(BfGpuHost *h, uint32_t texture, int width, int height, int opaque) {
    GpuFrame *f = take_frame(h, width, height);
    if (!f) return NULL;
    f->busy = 1;
    if (lane_post(h->lane, (Work){.kind = RUN_SHOOT, .thing = texture, .frame = f, .opaque = opaque})) {
        h->pending = 1;
        return f;
    }
    f->busy = 0;
    f->refs = 0;
    return NULL;
}

static JSValue read_pixels(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfGpuHost *h = bfgpu_host_of(ctx);
    uint32_t id;
    int32_t width, height;
    if (JS_ToUint32(ctx, &id, argv[0]) || JS_ToInt32(ctx, &width, argv[1]) || JS_ToInt32(ctx, &height, argv[2])) return JS_EXCEPTION;
    int opaque = JS_ToBool(ctx, argv[3]) > 0;
    if (!size_is_good(width, height)) return JS_ThrowRangeError(ctx, "the canvas is too large");
    size_t bytes = (size_t)width * (size_t)height * 4;
    uint8_t *out = calloc(1, bytes);
    if (!out) return JS_ThrowOutOfMemory(ctx);
    GpuFrame *f = h->lane && id ? shoot_texture(h, id, width, height, opaque) : NULL;
    if (f && bfgpu_settle(h) && !f->busy) {
        for (size_t i = 0; i < bytes; i += 4) {
            unsigned a = f->pixels[i + 3];
            for (int k = 0; k < 3; k++) {
                unsigned v = a ? (f->pixels[i + 2 - k] * 255u + a / 2) / a : 0;
                out[i + k] = (uint8_t)(v < 255 ? v : 255);
            }
            out[i + 3] = (uint8_t)a;
        }
    }
    if (f) f->refs--;
    JSValue made = JS_NewArrayBufferCopy(ctx, out, bytes);
    free(out);
    return made;
}

static JSValue set_canvas(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfGpuHost *h = bfgpu_host_of(ctx);
    int64_t node;
    uint32_t texture;
    int32_t width, height;
    if (JS_ToInt64(ctx, &node, argv[0]) || JS_ToUint32(ctx, &texture, argv[1]) || JS_ToInt32(ctx, &width, argv[2]) || JS_ToInt32(ctx, &height, argv[3])) return JS_EXCEPTION;
    int opaque = JS_ToBool(ctx, argv[4]) > 0;
    if (!size_is_good(width, height)) return JS_ThrowRangeError(ctx, "a WebGPU canvas of %d x %d is not possible. The limit is %d per side and %d pixels", width, height, LARGEST_SIDE, MOST_PIXELS);
    int at = 0;
    while (at < h->canvas_count && h->canvases[at].node != (uint64_t)node) at++;
    if (at == MOST_CANVASES) return JS_ThrowRangeError(ctx, "a film can have %d WebGPU canvases", MOST_CANVASES);
    if (at == h->canvas_count) h->canvases[h->canvas_count++] = (Canvas){.node = (uint64_t)node};
    Canvas *c = &h->canvases[at];
    c->texture = texture;
    c->width = width;
    c->height = height;
    c->opaque = opaque;
    c->touched = 1;
    return JS_UNDEFINED;
}

static uint16_t half_of(float v) {
    if (v <= 0) return 0;
    if (v >= 1) return 0x3C00;
    int power;
    float part = frexpf(v, &power);
    if (power < -13) return (uint16_t)(v * 16777216.0f + 0.5f);
    return (uint16_t)(((power + 14) << 10) + (int)((part * 2 - 1) * 1024 + 0.5f));
}

static JSValue make_texels(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    int32_t v[11];
    size_t length;
    for (int i = 0; i < 11; i++) if (JS_ToInt32(ctx, &v[i], argv[i + 1])) return JS_EXCEPTION;
    const int32_t from = v[0], from_w = v[1], from_h = v[2], x = v[3], y = v[4], w = v[5], h = v[6], flips = v[7], was = v[8], wanted = v[9], format = v[10];
    int channels = 4, kind = 0, swaps = 0;
    switch (format) {
        case 1: channels = 1; break;
        case 10: channels = 2; break;
        case 22: case 23: break;
        case 27: case 28: swaps = 1; break;
        case 30: kind = 3; break;
        case 9: channels = 1; kind = 1; break;
        case 21: channels = 2; kind = 1; break;
        case 40: kind = 1; break;
        case 14: channels = 1; kind = 2; break;
        case 33: channels = 2; kind = 2; break;
        case 41: kind = 2; break;
        default: return JS_ThrowTypeError(ctx, "this texture format cannot take a picture");
    }
    const uint8_t *in = JS_GetArrayBuffer(ctx, &length, argv[0]);
    if (!in || from < 0 || (size_t)from > length || from_w <= 0 || from_h <= 0 || x < 0 || y < 0 || w <= 0 || h <= 0 || (int64_t)x + w > from_w || (int64_t)y + h > from_h || (length - (size_t)from) / 4 / (size_t)from_w < (size_t)from_h)
        return JS_ThrowRangeError(ctx, "the picture is smaller than the copy");
    size_t each = kind == 3 ? 4 : (size_t)channels << kind, bytes = each * (size_t)w * (size_t)h;
    uint8_t *out = malloc(bytes);
    if (!out) return JS_ThrowOutOfMemory(ctx);
    for (int row = 0; row < h; row++) {
        const uint8_t *p = in + from + ((size_t)(y + (flips ? h - 1 - row : row)) * (size_t)from_w + (size_t)x) * 4;
        uint8_t *to = out + (size_t)row * (size_t)w * each;
        if (kind == 0 && channels == 4 && !swaps && was == wanted) {
            memcpy(to, p, (size_t)w * 4);
            continue;
        }
        for (int i = 0; i < w; i++, p += 4, to += each) {
            uint8_t c[4] = {p[0], p[1], p[2], p[3]};
            if (was != wanted && c[3] < 255) for (int k = 0; k < 3; k++) {
                unsigned n = wanted ? (c[k] * c[3] + 127u) / 255 : c[3] ? (c[k] * 255u + c[3] / 2) / c[3] : 0;
                c[k] = (uint8_t)(n < 255 ? n : 255);
            }
            if (kind == 3) {
                uint32_t packed = 0;
                for (int k = 0; k < 3; k++) packed |= (c[k] * 1023u + 127) / 255 << 10 * k;
                packed |= (c[3] * 3u + 127) / 255 << 30;
                memcpy(to, &packed, 4);
                continue;
            }
            for (int k = 0; k < channels; k++) {
                uint8_t n = c[swaps && k < 3 ? 2 - k : k];
                float real = (float)n / 255.0f;
                uint16_t half = kind == 1 ? half_of(real) : 0;
                if (kind == 0) to[k] = n;
                else if (kind == 1) memcpy(to + k * 2, &half, 2);
                else memcpy(to + k * 4, &real, 4);
            }
        }
    }
    JSValue made = JS_NewArrayBufferCopy(ctx, out, bytes);
    free(out);
    return made;
}

BfGpuHost *bfgpu_open(JSContext *ctx, JSValueConst bf) {
    BfGpuHost *h = calloc(1, sizeof *h);
    if (!h) return NULL;
    JSRuntime *rt = JS_GetRuntime(ctx);
    h->ctx = ctx;
    h->next_id = 1;
    JS_NewClassID(rt, &h->token_class);
    JS_NewClass(rt, h->token_class, &(JSClassDef){.class_name = "GpuToken", .finalizer = free_token});
    static const struct { const char *name; JSCFunction *run; int count; } ALL[] = {{"start", start, 1}, {"token", make_token, 0}, {"run", run, 2}, {"read", read_bytes, 3}, {"pixels", read_pixels, 4},
        {"canvas", set_canvas, 5}, {"texels", make_texels, 12}};
    JSValue gpu = JS_NewObject(ctx);
    for (size_t i = 0; i < sizeof ALL / sizeof *ALL; i++) JS_SetPropertyStr(ctx, gpu, ALL[i].name, JS_NewCFunction(ctx, ALL[i].run, ALL[i].name, ALL[i].count));
    JS_SetPropertyStr(ctx, bf, "gpu", gpu);
    return h;
}

void bfgpu_stop(BfGpuHost *h) {
    if (!h) return;
    lane_close(h->lane);
    h->lane = NULL;
}

void bfgpu_close(BfGpuHost *h) {
    if (!h) return;
    while (h->frames) {
        GpuFrame *f = h->frames;
        h->frames = f->next;
        if (f->busy) continue;
        free(f->pixels);
        free(f);
    }
    free(h->dead);
    free(h->spare);
    free(h);
}

uint64_t bfgpu_shoot(BfGpuHost *h, uint64_t node) {
    if (!h || !h->lane) return 0;
    for (int i = 0; i < h->canvas_count; i++) {
        Canvas *c = &h->canvases[i];
        if (c->node != node) continue;
        if (c->touched) {
            GpuFrame *f = shoot_texture(h, c->texture, c->width, c->height, c->opaque);
            if (!f) return 0;
            if (c->last) c->last->refs--;
            c->last = f;
            c->touched = 0;
        }
        if (!c->last) return 0;
        c->last->refs++;
        return (uint64_t)(uintptr_t)c->last;
    }
    return 0;
}

uint32_t bfgpu_settle(BfGpuHost *h) {
    if (!h || !h->lane) return 1;
    if (h->pending) {
        uint64_t serial = lane_post(h->lane, (Work){.kind = RUN_SETTLE});
        if (serial) wait_for(h, serial);
        h->pending = 0;
    }
    return !lane_is_dead(h->lane);
}

uint64_t bfgpu_frame_bytes(BfGpuHost *h) {
    uint64_t total = 0;
    for (int i = 0; h && i < h->canvas_count; i++) total += (uint64_t)h->canvases[i].width * (uint64_t)h->canvases[i].height * 4;
    return total;
}

void bfgpu_release(uint64_t frame) { ((GpuFrame *)(uintptr_t)frame)->refs--; }

uint64_t bfgpu_frame_size(uint64_t frame) {
    const GpuFrame *f = (const GpuFrame *)(uintptr_t)frame;
    return (uint64_t)f->width << 32 | (uint64_t)f->height;
}

void bfgpu_copy_frame(uint64_t frame, uint8_t *out, size_t length) {
    const GpuFrame *f = (const GpuFrame *)(uintptr_t)frame;
    size_t bytes = (size_t)f->width * (size_t)f->height * 4;
    memcpy(out, f->pixels, length < bytes ? length : bytes);
}

void bfgpu_prefer(const uint8_t *folder, size_t length, uint32_t warp) { lane_prefer(folder, length, (int)warp); }
#else
static JSValue no_webgpu(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) { return JS_ThrowPlainError(ctx, "WebGPU works only on Windows now"); }
BfGpuHost *bfgpu_open(JSContext *ctx, JSValueConst bf) {
    JSValue gpu = JS_NewObject(ctx);
    static const char *const NAMES[] = {"start", "token", "run", "read", "pixels", "canvas", "texels"};
    for (int i = 0; i < 7; i++) JS_SetPropertyStr(ctx, gpu, NAMES[i], JS_NewCFunction(ctx, no_webgpu, NAMES[i], 0));
    JS_SetPropertyStr(ctx, bf, "gpu", gpu);
    return NULL;
}
void bfgpu_stop(BfGpuHost *h) {}
void bfgpu_close(BfGpuHost *h) {}
uint64_t bfgpu_shoot(BfGpuHost *h, uint64_t node) { return 0; }
uint32_t bfgpu_settle(BfGpuHost *h) { return 1; }
uint64_t bfgpu_frame_bytes(BfGpuHost *h) { return 0; }
void bfgpu_release(uint64_t frame) {}
uint64_t bfgpu_frame_size(uint64_t frame) { return 0; }
void bfgpu_copy_frame(uint64_t frame, uint8_t *out, size_t length) {}
void bfgpu_prefer(const uint8_t *folder, size_t length, uint32_t warp) {}
#endif
