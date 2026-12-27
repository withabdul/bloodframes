#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
static DWORD bf_utc_zone(TIME_ZONE_INFORMATION *zone) {
    ZeroMemory(zone, sizeof *zone);
    return TIME_ZONE_ID_UNKNOWN;
}
#define GetTimeZoneInformation bf_utc_zone
#else
#if defined(__APPLE__)
#define _XOPEN_SOURCE 700
#define _DARWIN_C_SOURCE
#else
#define _GNU_SOURCE
#endif
#include <time.h>
#include <ucontext.h>
#define localtime_r gmtime_r
#endif
#include "../vendor/quickjs/quickjs-amalgam.c"
#include "../../gl/shim/webgl.h"
#include "../../gpu/shim/webgpu.h"
#include "../../canvas2d/shim/recorder.h"

enum { MOST_MESSAGE = 128 * 1024 * 1024 };
enum { FIBER_STACK = 4 * 1024 * 1024, SCRIPT_STACK = 1024 * 1024 };
enum { DONE = 0, FAILED = 1, ASKING = 2 };
enum { GPU_FRAME = 2 };

typedef struct {
    JSRuntime *rt;
    JSContext *ctx;
    JSValue bf;
    uint8_t *text;
    size_t text_len;
    double now_ms;
    uint64_t deadline;
    uint64_t memory;
    int kind;
    char *source;
    size_t source_len;
    char *name;
    uint32_t state;
    int answer_ok;
    int answer_is_buffer;
    uint8_t *answer;
    size_t answer_len;
    JSValue *rejected;
    JSValue *rejected_promises;
    int rejected_count;
    BfGlHost *gl;
    BfGpuHost *gpu;
    BfRecorder *recorder;
#if defined(_WIN32)
    void *fiber;
    void *caller;
#else
    ucontext_t fiber;
    ucontext_t caller;
    void *stack;
#endif
} BfScript;

static const char clock_js[] = {
#embed "../js/clock.js"
    , 0};
static const char web_js[] = {
#embed "../js/web.js"
    , 0};
static const char wire_js[] = {
#embed "../js/wire.js"
    , 0};
static const char style_js[] = {
#embed "../js/style.js"
    , 0};
static const char geometry_js[] = {
#embed "../js/geometry.js"
    , 0};
static const char dom_js[] = {
#embed "../js/dom.js"
    , 0};
static const char elements_js[] = {
#embed "../js/elements.js"
    , 0};
static const char svg_js[] = {
#embed "../js/svg.js"
    , 0};
static const char gl_js[] = {
#embed "../../gl/js/gl.js"
    , 0};
static const char canvas2d_js[] = {
#embed "../../canvas2d/js/canvas2d.js"
    , 0};
static const char page_js[] = {
#embed "../js/page.js"
    , 0};
static const char gpu_js[] = {
#embed "../../gpu/js/gpu.js"
    , 0};
static const char nest_js[] = {
#embed "../js/nest.js"
    , 0};
static const char extras_js[] = {
#embed "../js/extras.js"
    , 0};
static const char film_js[] = {
#embed "../js/film.js"
    , 0};

static const struct {
    const char *name;
    const char *source;
    size_t len;
} boot_scripts[] = {
    {"bf:clock.js", clock_js, sizeof clock_js - 1},
    {"bf:web.js", web_js, sizeof web_js - 1},
    {"bf:wire.js", wire_js, sizeof wire_js - 1},
    {"bf:style.js", style_js, sizeof style_js - 1},
    {"bf:geometry.js", geometry_js, sizeof geometry_js - 1},
    {"bf:dom.js", dom_js, sizeof dom_js - 1},
    {"bf:elements.js", elements_js, sizeof elements_js - 1},
    {"bf:svg.js", svg_js, sizeof svg_js - 1},
    {"bf:gl.js", gl_js, sizeof gl_js - 1},
    {"bf:canvas2d.js", canvas2d_js, sizeof canvas2d_js - 1},
    {"bf:page.js", page_js, sizeof page_js - 1},
    {"bf:gpu.js", gpu_js, sizeof gpu_js - 1},
    {"bf:nest.js", nest_js, sizeof nest_js - 1},
    {"bf:extras.js", extras_js, sizeof extras_js - 1},
    {"bf:film.js", film_js, sizeof film_js - 1},
};

static void to_caller(BfScript *s) {
#if defined(_WIN32)
    SwitchToFiber(s->caller);
#else
    swapcontext(&s->fiber, &s->caller);
#endif
}

static void to_script(BfScript *s) {
#if defined(_WIN32)
    int borrowed = IsThreadAFiber();
    s->caller = borrowed ? GetCurrentFiber() : ConvertThreadToFiberEx(NULL, FIBER_FLAG_FLOAT_SWITCH);
    SwitchToFiber(s->fiber);
    if (!borrowed) ConvertFiberToThread();
#else
    swapcontext(&s->caller, &s->fiber);
#endif
    bfgl_rest(s->gl);
}

static void replace_lone_surrogates(uint8_t *text, size_t len) {
    uint8_t *end = text + len, *at = text;
    while ((at = memchr(at, 0xED, (size_t)(end - at)))) {
        if (end - at >= 3 && at[1] >= 0xA0) {
            memcpy(at, "\xEF\xBF\xBD", 3);
            at += 3;
        } else at++;
    }
}

static void set_text(BfScript *s, const char *text, size_t len) {
    uint8_t *copy = malloc(len + 1);
    if (!copy) len = 0;
    else {
        memcpy(copy, text, len);
        copy[len] = 0;
        replace_lone_surrogates(copy, len);
    }
    free(s->text);
    s->text = copy;
    s->text_len = len;
}

enum { CLOCK_EVERY = 500 };

static int out_of_time(JSContext *ctx, void *opaque) {
    BfScript *s = opaque;
    ctx->interrupt_counter = CLOCK_EVERY;
    return s->deadline && js__hrtime_ns() > s->deadline;
}

static void *resize_answer(JSRuntime *rt, void *opaque, void *p, size_t size) {
    (void)opaque;
    if (size) return js_realloc_rt(rt, p, size);
    js_free_rt(rt, p);
    return NULL;
}

static JSValue host_now(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    return JS_NewFloat64(ctx, ((BfScript *)JS_GetContextOpaque(ctx))->now_ms);
}

static JSValue host_set_now(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfScript *s = JS_GetContextOpaque(ctx);
    double ms;
    if (JS_ToFloat64(ctx, &ms, argv[0])) return JS_EXCEPTION;
    s->now_ms = ms;
    return JS_UNDEFINED;
}

BfGlHost *bfgl_host_of(JSContext *ctx) { return ((BfScript *)JS_GetContextOpaque(ctx))->gl; }
void bfgpu_give_time(JSContext *ctx, uint64_t began) {
    BfScript *s = JS_GetContextOpaque(ctx);
    if (s->deadline) s->deadline += js__hrtime_ns() - began;
}
uint64_t bfgpu_time_now(void) { return js__hrtime_ns(); }
BfGpuHost *bfgpu_host_of(JSContext *ctx) { return ((BfScript *)JS_GetContextOpaque(ctx))->gpu; }

static uint32_t ask(BfScript *s, const char *payload, size_t len) {
    set_text(s, payload, len);
    s->state = ASKING;
    to_caller(s);
    s->ctx->interrupt_counter = 1;
    return s->answer_ok;
}

BfRecorder *bfscript_recorder_of(JSContext *ctx) { return ((BfScript *)JS_GetContextOpaque(ctx))->recorder; }

int bfscript_ask_blood(JSContext *ctx, const char *payload) {
    BfScript *s = JS_GetContextOpaque(ctx);
    if (ask(s, payload, strlen(payload))) return 1;
    if (s->answer) JS_ThrowTypeError(ctx, "%.*s", (int)s->answer_len, (char *)s->answer);
    else JS_ThrowOutOfMemory(ctx);
    return 0;
}

static JSValue too_much_text(JSContext *ctx) {
    return JS_ThrowRangeError(ctx, "the scripts change more than %d MB of text in one step", MOST_MESSAGE >> 20);
}

static JSValue host_ask(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfScript *s = JS_GetContextOpaque(ctx);
    size_t len;
    const char *payload = JS_ToCStringLen(ctx, &len, argv[0]);
    if (!payload) return JS_EXCEPTION;
    if (len > MOST_MESSAGE) {
        JS_FreeCString(ctx, payload);
        return too_much_text(ctx);
    }
    uint32_t ok = ask(s, payload, len);
    JS_FreeCString(ctx, payload);
    if (!s->answer) return JS_ThrowOutOfMemory(ctx);
    if (!ok) return JS_ThrowTypeError(ctx, "%.*s", (int)s->answer_len, (char *)s->answer);
    if (!s->answer_is_buffer) return JS_NewStringLen(ctx, (char *)s->answer, s->answer_len);
    uint8_t *taken = s->answer;
    s->answer = NULL;
    return JS_NewArrayBuffer(ctx, taken, s->answer_len, 0, resize_answer, NULL, false);
}

static JSValue host_utf8(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    size_t len;
    uint32_t from, count;
    if (JS_ToUint32(ctx, &from, argv[1]) || JS_ToUint32(ctx, &count, argv[2])) return JS_EXCEPTION;
    uint8_t *bytes = JS_GetArrayBuffer(ctx, &len, argv[0]);
    if (!bytes) return JS_ThrowTypeError(ctx, "text needs bytes");
    if ((uint64_t)from + count > len) return JS_ThrowRangeError(ctx, "the range is outside the buffer");
    return JS_NewStringLen(ctx, (char *)bytes + from, count);
}

static JSValue host_base64(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    static const char SIGNS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t len, at = 0;
    uint8_t *bytes = JS_GetArrayBuffer(ctx, &len, argv[0]);
    if (!bytes) return JS_ThrowTypeError(ctx, "base64 needs bytes");
    char *out = js_malloc(ctx, len / 3 * 4 + 5);
    if (!out) return JS_EXCEPTION;
    for (size_t i = 0; i < len; i += 3) {
        uint32_t v = (uint32_t)bytes[i] << 16 | (i + 1 < len ? bytes[i + 1] << 8 : 0) | (i + 2 < len ? bytes[i + 2] : 0);
        out[at++] = SIGNS[v >> 18];
        out[at++] = SIGNS[v >> 12 & 63];
        out[at++] = i + 1 < len ? SIGNS[v >> 6 & 63] : '=';
        out[at++] = i + 2 < len ? SIGNS[v & 63] : '=';
    }
    JSValue text = JS_NewStringLen(ctx, out, at);
    js_free(ctx, out);
    return text;
}

static JSValue host_premultiply(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    size_t len;
    uint8_t *px = JS_GetArrayBuffer(ctx, &len, argv[0]);
    if (!px) return JS_ThrowTypeError(ctx, "the picture has no bytes");
    for (size_t i = 0; i + 3 < len; i += 4)
        for (int k = 0; k < 3; k++) px[i + k] = (uint8_t)((px[i + k] * px[i + 3] + 127) / 255);
    return JS_UNDEFINED;
}

static char *copy_js_string(JSContext *ctx, JSValue v) {
    const char *text = JS_ToCString(ctx, v);
    char *out = text ? js_strdup(ctx, text) : NULL;
    JS_FreeCString(ctx, text);
    JS_FreeValue(ctx, v);
    return out;
}

static char *resolve_module(JSContext *ctx, const char *base, const char *name, void *opaque) {
    BfScript *s = opaque;
    JSValue args[2] = {JS_NewString(ctx, base), JS_NewString(ctx, name)};
    JSValue f = JS_GetPropertyStr(ctx, s->bf, "resolve");
    JSValue v = JS_Call(ctx, f, s->bf, 2, args);
    JS_FreeValue(ctx, f);
    JS_FreeValue(ctx, args[0]);
    JS_FreeValue(ctx, args[1]);
    return JS_IsException(v) ? NULL : copy_js_string(ctx, v);
}

static JSModuleDef *load_module(JSContext *ctx, const char *name, void *opaque) {
    BfScript *s = opaque;
    size_t len = strlen(name) + 5;
    char *payload = js_malloc(ctx, len + 1);
    if (!payload) return NULL;
    snprintf(payload, len + 1, "load\x1f%s", name);
    uint32_t ok = ask(s, payload, len);
    js_free(ctx, payload);
    if (!s->answer) {
        JS_ThrowOutOfMemory(ctx);
        return NULL;
    }
    if (!ok) {
        JS_ThrowTypeError(ctx, "module \"%s\" cannot be loaded: %.*s", name, (int)s->answer_len, (char *)s->answer);
        return NULL;
    }
    char *code = (char *)s->answer;
    s->answer = NULL;
    JSValue v = JS_Eval(ctx, code, s->answer_len, name, JS_EVAL_TYPE_MODULE | JS_EVAL_FLAG_COMPILE_ONLY);
    js_free(ctx, code);
    if (JS_IsException(v)) return NULL;
    JSModuleDef *m = JS_VALUE_GET_PTR(v);
    JS_FreeValue(ctx, v);
    return m;
}

static void track_rejection(JSContext *ctx, JSValueConst promise, JSValueConst reason, bool handled, void *opaque) {
    BfScript *s = opaque;
    if (handled) {
        for (int i = 0; i < s->rejected_count; i++) {
            if (JS_VALUE_GET_PTR(s->rejected_promises[i]) != JS_VALUE_GET_PTR(promise)) continue;
            JS_FreeValue(ctx, s->rejected[i]);
            JS_FreeValue(ctx, s->rejected_promises[i]);
            s->rejected_count--;
            s->rejected[i] = s->rejected[s->rejected_count];
            s->rejected_promises[i] = s->rejected_promises[s->rejected_count];
            return;
        }
        return;
    }
    size_t size = (size_t)(s->rejected_count + 1) * sizeof(JSValue);
    JSValue *reasons = realloc(s->rejected, size);
    if (!reasons) return;
    s->rejected = reasons;
    JSValue *promises = realloc(s->rejected_promises, size);
    if (!promises) return;
    s->rejected_promises = promises;
    s->rejected[s->rejected_count] = JS_DupValue(ctx, reason);
    s->rejected_promises[s->rejected_count++] = JS_DupValue(ctx, promise);
}

static int fatal(BfScript *s, JSValue error) {
    const char *text = JS_IsNull(error) ? NULL : JS_ToCString(s->ctx, error);
    if (!text) JS_FreeValue(s->ctx, JS_GetException(s->ctx));
    const char *shown = text ? text : "InternalError: out of memory";
    if (s->deadline && js__hrtime_ns() > s->deadline) shown = "the script ran for too long and was stopped";
    set_text(s, shown, strlen(shown));
    if (text) JS_FreeCString(s->ctx, text);
    JS_FreeValue(s->ctx, error);
    return FAILED;
}

static int fault(BfScript *s, JSValue error) {
    if (JS_IsUncatchableError(error)) return fatal(s, error);
    JSValue f = JS_GetPropertyStr(s->ctx, s->bf, "fault");
    JSValue v = JS_Call(s->ctx, f, s->bf, 1, &error);
    JS_FreeValue(s->ctx, f);
    JS_FreeValue(s->ctx, error);
    if (JS_IsException(v)) return fatal(s, JS_GetException(s->ctx));
    JS_FreeValue(s->ctx, v);
    return DONE;
}

static int run_jobs(BfScript *s) {
    JSContext *ctx;
    int job;
    for (;;) {
        while ((job = JS_ExecutePendingJob(s->rt, &ctx)) > 0) {}
        if (job < 0) {
            if (fault(s, JS_GetException(s->ctx)) == FAILED) return FAILED;
            continue;
        }
        if (!s->rejected_count) return DONE;
        s->rejected_count--;
        JS_FreeValue(s->ctx, s->rejected_promises[s->rejected_count]);
        if (fault(s, s->rejected[s->rejected_count]) == FAILED) return FAILED;
    }
}

static int run_one(BfScript *s) {
    JSContext *ctx = s->ctx;
    JSValue v;
    JS_UpdateStackTop(s->rt);
    if (s->kind == 2) {
        JSValue f = JS_GetPropertyStr(ctx, s->bf, s->name);
        JSValue arg = JS_NewStringLen(ctx, s->source, s->source_len);
        v = JS_Call(ctx, f, s->bf, 1, &arg);
        JS_FreeValue(ctx, arg);
        JS_FreeValue(ctx, f);
    } else {
        v = JS_Eval(ctx, s->source, s->source_len, s->name, s->kind == 1 ? JS_EVAL_TYPE_MODULE : JS_EVAL_TYPE_GLOBAL);
    }
    if (JS_IsException(v)) {
        if (fault(s, JS_GetException(ctx)) == FAILED) return FAILED;
        if (run_jobs(s) == FAILED) return FAILED;
        set_text(s, "", 0);
        return DONE;
    }
    if (run_jobs(s) == FAILED) {
        JS_FreeValue(ctx, v);
        return FAILED;
    }
    set_text(s, "", 0);
    if (JS_IsString(v)) {
        size_t len;
        const char *text = JS_ToCStringLen(ctx, &len, v);
        int fits = text && len <= MOST_MESSAGE;
        if (fits) set_text(s, text, len);
        if (text) JS_FreeCString(ctx, text);
        if (!fits) {
            JS_FreeValue(ctx, v);
            if (text) too_much_text(ctx);
            return fatal(s, JS_GetException(ctx));
        }
    }
    JS_FreeValue(ctx, v);
    return DONE;
}

#if defined(_WIN32)
static void WINAPI fiber_main(void *p) {
    BfScript *s = p;
#else
static void fiber_main(unsigned low, unsigned high) {
    BfScript *s = (BfScript *)(((uintptr_t)high << 32) | low);
#endif
    for (;;) {
        s->state = run_one(s);
        to_caller(s);
    }
}

static int boot(BfScript *s, const char *source, size_t len, const char *name) {
    JSValue v = JS_Eval(s->ctx, source, len, name, JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(v)) {
        JSValue e = JS_GetException(s->ctx);
        JSValue stack = JS_GetPropertyStr(s->ctx, e, "stack");
        const char *text = JS_ToCString(s->ctx, stack), *message = JS_ToCString(s->ctx, e);
        fprintf(stderr, "%s: %s\n%s\n", name, message ? message : "", text ? text : "");
        if (text) JS_FreeCString(s->ctx, text);
        if (message) JS_FreeCString(s->ctx, message);
        JS_FreeValue(s->ctx, stack);
        JS_FreeValue(s->ctx, e);
        return 0;
    }
    JS_FreeValue(s->ctx, v);
    return 1;
}

void bfscript_close(uint64_t handle) {
    BfScript *s = (BfScript *)(uintptr_t)handle;
    bfgl_close(s->gl);
    bfgpu_stop(s->gpu);
    if (s->ctx) {
        JS_UpdateStackTop(s->rt);
        for (int i = 0; i < s->rejected_count; i++) {
            JS_FreeValue(s->ctx, s->rejected[i]);
            JS_FreeValue(s->ctx, s->rejected_promises[i]);
        }
        JS_FreeValue(s->ctx, s->bf);
        js_free_rt(s->rt, s->answer);
        bfscript_recorder_empty(s->recorder);
        JS_FreeContext(s->ctx);
    }
    if (s->rt) JS_FreeRuntime(s->rt);
    bfgpu_close(s->gpu);
    bfscript_recorder_close(s->recorder);
#if defined(_WIN32)
    if (s->fiber) DeleteFiber(s->fiber);
#else
    free(s->stack);
#endif
    free(s->rejected);
    free(s->rejected_promises);
    free(s->source);
    free(s->name);
    free(s->text);
    free(s);
}

void bfscript_hold_memory(uint64_t handle, uint64_t bytes) {
    BfScript *s = (BfScript *)(uintptr_t)handle;
    JS_SetMemoryLimit(s->rt, bytes < s->memory ? (size_t)(s->memory - bytes) : 1);
}

uint64_t bfscript_open(uint64_t memory) {
    BfScript *s = calloc(1, sizeof *s);
    if (!s) return 0;
    s->bf = JS_UNDEFINED;
    s->rt = JS_NewRuntime();
    s->ctx = s->rt ? JS_NewContext(s->rt) : NULL;
    if (!s->ctx) {
        bfscript_close((uint64_t)(uintptr_t)s);
        return 0;
    }
    s->memory = memory;
    JS_SetMemoryLimit(s->rt, (size_t)memory);
    JS_SetMaxStackSize(s->rt, SCRIPT_STACK);
    JS_SetContextOpaque(s->ctx, s);
    JS_SetInterruptHandler(s->rt, out_of_time, s);
    JS_SetModuleLoaderFunc(s->rt, resolve_module, load_module, s);
    JS_SetHostPromiseRejectionTracker(s->rt, track_rejection, s);
    JSValue global = JS_GetGlobalObject(s->ctx);
    JSValue host = JS_NewObject(s->ctx);
    JS_SetPropertyStr(s->ctx, host, "now", JS_NewCFunction(s->ctx, host_now, "now", 0));
    JS_SetPropertyStr(s->ctx, host, "setNow", JS_NewCFunction(s->ctx, host_set_now, "setNow", 1));
    JS_SetPropertyStr(s->ctx, host, "ask", JS_NewCFunction(s->ctx, host_ask, "ask", 1));
    JS_SetPropertyStr(s->ctx, host, "utf8", JS_NewCFunction(s->ctx, host_utf8, "utf8", 3));
    JS_SetPropertyStr(s->ctx, host, "base64", JS_NewCFunction(s->ctx, host_base64, "base64", 1));
    JS_SetPropertyStr(s->ctx, host, "premultiply", JS_NewCFunction(s->ctx, host_premultiply, "premultiply", 1));
    s->gl = bfgl_open(s->ctx, host);
    s->gpu = bfgpu_open(s->ctx, host);
    s->recorder = bfscript_recorder_open(s->ctx, host);
    JS_SetPropertyStr(s->ctx, global, "__bf", JS_DupValue(s->ctx, host));
    s->bf = host;
    int ok = s->recorder != NULL;
    for (size_t i = 0; ok && i < sizeof boot_scripts / sizeof boot_scripts[0]; i++)
        ok = boot(s, boot_scripts[i].source, boot_scripts[i].len, boot_scripts[i].name);
    JSAtom name = JS_NewAtom(s->ctx, "__bf");
    JS_DeleteProperty(s->ctx, global, name, 0);
    JS_FreeAtom(s->ctx, name);
    JS_FreeValue(s->ctx, global);
#if defined(_WIN32)
    if (ok) s->fiber = CreateFiberEx(64 * 1024, FIBER_STACK, FIBER_FLAG_FLOAT_SWITCH, fiber_main, s);
    ok = ok && s->fiber;
#else
    s->stack = ok ? malloc(FIBER_STACK) : NULL;
    ok = ok && s->stack && !getcontext(&s->fiber);
    if (ok) {
        s->fiber.uc_stack.ss_sp = s->stack;
        s->fiber.uc_stack.ss_size = FIBER_STACK;
        s->fiber.uc_link = NULL;
        makecontext(&s->fiber, (void (*)(void))fiber_main, 2, (unsigned)(uintptr_t)s, (unsigned)((uint64_t)(uintptr_t)s >> 32));
    }
#endif
    if (ok) return (uint64_t)(uintptr_t)s;
    bfscript_close((uint64_t)(uintptr_t)s);
    return 0;
}

static char *copy_bytes(const uint8_t *bytes, size_t len) {
    char *out = malloc(len + 1);
    if (!out) return NULL;
    if (len) memcpy(out, bytes, len);
    out[len] = 0;
    return out;
}

uint32_t bfscript_start(uint64_t handle, uint32_t kind, const uint8_t *source, size_t len, const uint8_t *name, size_t name_len, double limit_ms) {
    BfScript *s = (BfScript *)(uintptr_t)handle;
    free(s->source);
    free(s->name);
    s->source = copy_bytes(source, len);
    s->source_len = len;
    s->name = copy_bytes(name, name_len);
    s->kind = (int)kind;
    if (!s->source || !s->name) {
        static const char full[] = "the computer has no free memory for the script";
        set_text(s, full, sizeof full - 1);
        return FAILED;
    }
    s->deadline = js__hrtime_ns() + (uint64_t)(limit_ms * 1e6);
    to_script(s);
    return s->state;
}

uint32_t bfscript_answer(uint64_t handle, uint32_t ok, uint32_t is_buffer, const uint8_t *bytes, size_t len) {
    BfScript *s = (BfScript *)(uintptr_t)handle;
    js_free_rt(s->rt, s->answer);
    s->answer = js_malloc_rt(s->rt, len + 1);
    if (s->answer) {
        if (len) memcpy(s->answer, bytes, len);
        s->answer[len] = 0;
    }
    s->answer_len = len;
    s->answer_ok = (int)ok;
    s->answer_is_buffer = (int)is_buffer;
    to_script(s);
    return s->state;
}

uint64_t bfscript_text_len(uint64_t handle) { return ((BfScript *)(uintptr_t)handle)->text_len; }

void bfscript_copy_text(uint64_t handle, uint8_t *out, size_t len) {
    BfScript *s = (BfScript *)(uintptr_t)handle;
    size_t n = len < s->text_len ? len : s->text_len;
    if (n) memcpy(out, s->text, n);
}

uint64_t bfscript_shoot(uint64_t handle, uint64_t node) {
    BfScript *s = (BfScript *)(uintptr_t)handle;
    uint64_t frame = bfgl_shoot(s->gl, node);
    bfgl_rest(s->gl);
    if (frame) return frame;
    frame = bfgpu_shoot(s->gpu, node);
    return frame ? frame | GPU_FRAME : 0;
}

uint32_t bfscript_settle(uint64_t handle) {
    BfScript *s = (BfScript *)(uintptr_t)handle;
    uint32_t ok = bfgl_settle(s->gl);
    bfgl_rest(s->gl);
    if (!ok) return 0;
    return bfgpu_settle(s->gpu) ? 1 : 2;
}

uint64_t bfscript_canvas_bytes(uint64_t handle) {
    BfScript *s = (BfScript *)(uintptr_t)handle;
    return bfgl_frame_bytes(s->gl) + bfgpu_frame_bytes(s->gpu);
}

static int is_still(uint64_t frame) { return frame & 1; }
static int is_gpu(uint64_t frame) { return (frame & GPU_FRAME) != 0; }

void bfscript_release(uint64_t handle, uint64_t frame) {
    if (is_still(frame)) bfscript_still_drop(frame - 1);
    else if (is_gpu(frame)) bfgpu_release(frame - GPU_FRAME);
    else bfgl_release(((BfScript *)(uintptr_t)handle)->gl, frame);
}

void bfscript_hold(uint64_t frame) { bfscript_still_hold(frame - 1); }

uint64_t bfscript_keep(uint64_t handle, uint32_t width, uint32_t height, const uint8_t *pixels, size_t length) {
    uint64_t still = bfscript_still_make(((BfScript *)(uintptr_t)handle)->recorder, width, height, pixels, length);
    return still ? still + 1 : 0;
}

uint64_t bfscript_frame_size(uint64_t frame) {
    if (is_gpu(frame)) return bfgpu_frame_size(frame - GPU_FRAME);
    return is_still(frame) ? bfscript_still_size(frame - 1) : bfgl_frame_size(frame);
}

void bfscript_copy_frame(uint64_t frame, uint8_t *out, size_t length) {
    if (is_still(frame)) bfscript_still_copy(frame - 1, out, length);
    else if (is_gpu(frame)) bfgpu_copy_frame(frame - GPU_FRAME, out, length);
    else bfgl_copy_frame(frame, out, length);
}

uint64_t bfscript_drawing_size(uint64_t handle, uint32_t part) { return bfscript_recorder_size(((BfScript *)(uintptr_t)handle)->recorder, part); }

void bfscript_copy_drawing(uint64_t handle, uint32_t part, uint8_t *out, size_t length) {
    bfscript_recorder_copy(((BfScript *)(uintptr_t)handle)->recorder, part, out, length);
}
