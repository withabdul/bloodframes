#include "recorder.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { MOST_NUMBERS_WAITING = 1 << 17, MOST_BYTES_WAITING = 32 << 20, MOST_TRACE = 1 << 24, IDLE_STILLS = 16, IDLE_ROOM = 8 << 20 };
enum { SELECT = 20, COLOR = 26, FILL = 50, STROKE = 51, CLIP = 52, TRACE = 62 };

typedef struct { double *at; size_t count, room; } Numbers;
typedef struct Still Still;
struct Still { uint8_t *pixels; size_t bytes; uint32_t width, height; int refs; Still *next; };
typedef struct { uint32_t id; } Pen;
typedef struct { BfRecorder *recorder; uint32_t id; } Token;

struct BfRecorder {
    JSContext *ctx;
    JSClassID pen_class, path_class, token_class;
    Numbers ops;
    uint8_t *bytes;
    size_t byte_count, byte_room;
    uint32_t selected;
    int sending;
    Still *stills;
    uint32_t *dead;
    size_t dead_count, token_count, dead_room;
};

static BfRecorder *recorder(JSContext *ctx) { return bfscript_recorder_of(ctx); }

static void *grow_counted(BfRecorder *r, void *old, size_t size) {
    JSRuntime *rt = JS_GetRuntime(r->ctx);
    void *grown = js_realloc_rt(rt, old, size);
    if (grown) return grown;
    JS_RunGC(rt);
    return js_realloc_rt(rt, old, size);
}

static int make_room(BfRecorder *r, Numbers *n, size_t more) {
    if (n->count + more <= n->room) return 1;
    size_t room = n->room ? n->room : 64;
    while (room < n->count + more) room *= 2;
    double *at = grow_counted(r, n->at, room * sizeof *at);
    if (!at) return 0;
    n->at = at;
    n->room = room;
    return 1;
}

static void drop_large_room(BfRecorder *r) {
    JSRuntime *rt = JS_GetRuntime(r->ctx);
    if (r->ops.room * sizeof *r->ops.at > IDLE_ROOM) {
        js_free_rt(rt, r->ops.at);
        r->ops = (Numbers){0};
    }
    if (r->byte_room > IDLE_ROOM) {
        js_free_rt(rt, r->bytes);
        r->bytes = NULL;
        r->byte_room = 0;
    }
}

static JSValue send(JSContext *ctx, BfRecorder *r) {
    if (r->sending || (!r->ops.count && !r->byte_count)) return JS_UNDEFINED;
    r->sending = 1;
    int ok = bfscript_ask_blood(ctx, "draw");
    r->sending = 0;
    r->ops.count = r->byte_count = 0;
    r->selected = 0;
    drop_large_room(r);
    return ok ? JS_UNDEFINED : JS_EXCEPTION;
}

static JSValue sent_if_full(JSContext *ctx, BfRecorder *r) {
    return r->ops.count > MOST_NUMBERS_WAITING || r->byte_count > MOST_BYTES_WAITING ? send(ctx, r) : JS_UNDEFINED;
}

static double *command(BfRecorder *r, uint32_t pen, int op, size_t count) {
    int select = pen && r->selected != pen;
    if (!make_room(r, &r->ops, count + 1 + (select ? 2 : 0))) return NULL;
    double *at = r->ops.at + r->ops.count;
    if (select) {
        *at++ = SELECT + 256.0;
        *at++ = pen;
        r->selected = pen;
        r->ops.count += 2;
    }
    *at = op + 256.0 * (double)count;
    r->ops.count += count + 1;
    return at + 1;
}

static double *path_command(JSContext *ctx, Numbers *n, int op, size_t count) {
    if (n->count + count + 1 > MOST_TRACE) {
        JS_ThrowRangeError(ctx, "a Path2D has too many parts");
        return NULL;
    }
    if (!make_room(recorder(ctx), n, count + 1)) {
        JS_ThrowOutOfMemory(ctx);
        return NULL;
    }
    double *at = n->at + n->count;
    *at = op + 256.0 * (double)count;
    n->count += count + 1;
    return at + 1;
}

typedef struct { const char *name; int op, needed, taken, on_path, flag; } Method;

static const Method METHODS[] = {
    {"moveTo", 1, 2, 2, 1, 0}, {"lineTo", 2, 2, 2, 1, 0}, {"quadraticCurveTo", 3, 4, 4, 1, 0}, {"bezierCurveTo", 4, 6, 6, 1, 0},
    {"closePath", 5, 0, 0, 1, 0}, {"rect", 6, 4, 4, 1, 0}, {"arc", 7, 5, 6, 1, 1}, {"arcTo", 8, 5, 5, 1, 0}, {"ellipse", 9, 7, 8, 1, 1},
    {"beginPath", 23, 0, 0, 0, 0}, {"fillRect", 56, 4, 4, 0, 0}, {"strokeRect", 57, 4, 4, 0, 0}, {"clearRect", 58, 4, 4, 0, 0},
    {"translate", 46, 2, 2, 0, 0}, {"scale", 47, 2, 2, 0, 0}, {"rotate", 48, 1, 1, 0, 0}, {"transform", 24, 6, 6, 0, 0},
};
enum { METHOD_COUNT = sizeof METHODS / sizeof METHODS[0] };

static int read_numbers(JSContext *ctx, const Method *m, int argc, JSValueConst *argv, double *out) {
    int finite = 1;
    if (argc < m->needed) {
        JS_ThrowTypeError(ctx, "%s needs %d arguments, but it has %d", m->name, m->needed, argc);
        return -1;
    }
    for (int i = 0; i < m->taken; i++) {
        if (m->flag && i == m->taken - 1) out[i] = i < argc && JS_ToBool(ctx, argv[i]) > 0;
        else if (JS_ToFloat64(ctx, &out[i], argv[i])) return -1;
        finite &= isfinite(out[i]) != 0;
    }
    if (!finite) return 0;
    double small = m->op == 7 ? out[2] : m->op == 8 ? out[4] : m->op == 9 ? fmin(out[2], out[3]) : 0;
    if (small < 0) {
        JS_ThrowRangeError(ctx, "%s: the radius %g is negative", m->name, small);
        return -1;
    }
    return 1;
}

static JSValue run_method(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv, int magic) {
    BfRecorder *r = recorder(ctx);
    const Method *m = &METHODS[magic];
    double numbers[8];
    Pen *pen = JS_GetOpaque(self, r->pen_class);
    Numbers *path = pen || !m->on_path ? NULL : JS_GetOpaque(self, r->path_class);
    if (!pen && !path) return JS_ThrowTypeError(ctx, "%s: this is not a canvas context", m->name);
    int state = read_numbers(ctx, m, argc, argv, numbers);
    if (state <= 0) return state ? JS_EXCEPTION : JS_UNDEFINED;
    double *to = pen ? command(r, pen->id, m->op, (size_t)m->taken) : path_command(ctx, path, m->op, (size_t)m->taken);
    if (!to) return pen ? JS_ThrowOutOfMemory(ctx) : JS_EXCEPTION;
    memcpy(to, numbers, (size_t)m->taken * sizeof *to);
    return pen ? sent_if_full(ctx, r) : JS_UNDEFINED;
}

static const struct { const char *name; int op, path_op; } PAINTERS[] = {{"fill", FILL, 53}, {"stroke", STROKE, 54}, {"clip", CLIP, 55}, {"bfTrace", TRACE, TRACE}};

static int read_rule(JSContext *ctx, JSValueConst v, double *rule) {
    const char *text = JS_ToCString(ctx, v);
    if (!text) return 0;
    int odd = !strcmp(text, "evenodd"), known = odd || !strcmp(text, "nonzero");
    if (!known) JS_ThrowTypeError(ctx, "the fill rule \"%s\" is not known", text);
    JS_FreeCString(ctx, text);
    *rule = odd;
    return known;
}

static JSValue run_painter(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv, int magic) {
    BfRecorder *r = recorder(ctx);
    Pen *pen = JS_GetOpaque(self, r->pen_class);
    if (!pen) return JS_ThrowTypeError(ctx, "%s: this is not a canvas context", PAINTERS[magic].name);
    int op = PAINTERS[magic].op, given = argc > 0 && JS_IsObject(argv[0]);
    JSValueConst rule_text = given ? (argc > 1 ? argv[1] : JS_UNDEFINED) : (argc > 0 ? argv[0] : JS_UNDEFINED);
    double rule = 0;
    if (op != STROKE && !JS_IsUndefined(rule_text) && !read_rule(ctx, rule_text, &rule)) return JS_EXCEPTION;
    Numbers *path = given ? JS_GetOpaque(argv[0], r->path_class) : NULL;
    if (given && !path) return JS_ThrowTypeError(ctx, "%s needs a Path2D", PAINTERS[magic].name);
    double *to = command(r, pen->id, given ? PAINTERS[magic].path_op : op, 1 + (path ? path->count : 0));
    if (!to) return JS_ThrowOutOfMemory(ctx);
    *to = rule;
    if (path && path->count) memcpy(to + 1, path->at, path->count * sizeof *to);
    return sent_if_full(ctx, r);
}

static int pen_of(JSContext *ctx, BfRecorder *r, JSValueConst v, uint32_t *id) {
    Pen *pen = JS_GetOpaque(v, r->pen_class);
    *id = pen ? pen->id : 0;
    if (pen || JS_IsNull(v)) return 1;
    JS_ThrowTypeError(ctx, "this is not a canvas context");
    return 0;
}

static JSValue record(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfRecorder *r = recorder(ctx);
    double small[16], *numbers = small;
    uint32_t id, op;
    if (argc < 2 || !pen_of(ctx, r, argv[0], &id) || JS_ToUint32(ctx, &op, argv[1])) return JS_EXCEPTION;
    int count = argc - 2;
    if (count > 16 && !(numbers = js_malloc(ctx, (size_t)count * sizeof *numbers))) return JS_EXCEPTION;
    JSValue out = JS_UNDEFINED;
    for (int i = 0; i < count; i++)
        if (JS_ToFloat64(ctx, &numbers[i], argv[i + 2])) {
            out = JS_EXCEPTION;
            break;
        }
    if (!JS_IsException(out)) {
        double *to = command(r, id, (int)op, (size_t)count);
        if (!to) out = JS_ThrowOutOfMemory(ctx);
        else {
            if (count) memcpy(to, numbers, (size_t)count * sizeof *to);
            out = sent_if_full(ctx, r);
        }
    }
    if (numbers != small) js_free(ctx, numbers);
    return out;
}

static int keep_bytes(BfRecorder *r, const uint8_t *from, size_t length) {
    if (r->byte_count + length > r->byte_room) {
        size_t room = r->byte_room ? r->byte_room : 4096;
        while (room < r->byte_count + length) room *= 2;
        uint8_t *bytes = grow_counted(r, r->bytes, room);
        if (!bytes) return 0;
        r->bytes = bytes;
        r->byte_room = room;
    }
    if (length) memcpy(r->bytes + r->byte_count, from, length);
    r->byte_count += length;
    return 1;
}

static uint8_t *view_bytes(JSContext *ctx, JSValueConst v, size_t *length) {
    size_t offset = 0, size = 0, each = 0, whole = 0;
    if (JS_GetTypedArrayType(v) < 0) {
        uint8_t *all = JS_GetArrayBuffer(ctx, length, v);
        if (!all) JS_FreeValue(ctx, JS_GetException(ctx));
        return all;
    }
    JSValue buffer = JS_GetTypedArrayBuffer(ctx, v, &offset, &size, &each);
    if (JS_IsException(buffer)) {
        JS_FreeValue(ctx, JS_GetException(ctx));
        return NULL;
    }
    uint8_t *all = JS_GetArrayBuffer(ctx, &whole, buffer);
    if (!all) JS_FreeValue(ctx, JS_GetException(ctx));
    JS_FreeValue(ctx, buffer);
    if (!all || offset > whole || size > whole - offset) return NULL;
    *length = size;
    return all + offset;
}

static JSValue record_bytes(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfRecorder *r = recorder(ctx);
    double numbers[16];
    uint32_t id, op;
    if (argc < 3 || argc > 17 || !pen_of(ctx, r, argv[0], &id) || JS_ToUint32(ctx, &op, argv[1])) return JS_ThrowTypeError(ctx, "the canvas command is not complete");
    int count = argc - 3;
    for (int i = 0; i < count; i++) if (JS_ToFloat64(ctx, &numbers[i], argv[i + 3])) return JS_EXCEPTION;
    size_t length = 0, start = r->byte_count;
    int kept;
    if (JS_IsString(argv[2])) {
        const char *text = JS_ToCStringLen(ctx, &length, argv[2]);
        if (!text) return JS_EXCEPTION;
        kept = keep_bytes(r, (const uint8_t *)text, length);
        JS_FreeCString(ctx, text);
    } else {
        const uint8_t *from = view_bytes(ctx, argv[2], &length);
        if (!from && length) return JS_ThrowTypeError(ctx, "the picture has no bytes");
        kept = keep_bytes(r, from, length);
    }
    double *to = kept ? command(r, id, (int)op, (size_t)count + 2) : NULL;
    if (!to) return JS_ThrowOutOfMemory(ctx);
    if (count) memcpy(to, numbers, (size_t)count * sizeof *to);
    to[count] = (double)start;
    to[count + 1] = (double)length;
    return sent_if_full(ctx, r);
}

static int hex_digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

static int read_hex(const char *text, size_t length, double *out) {
    int digits[8];
    if (length != 3 && length != 4 && length != 6 && length != 8) return 0;
    for (size_t i = 0; i < length; i++) if ((digits[i] = hex_digit(text[i])) < 0) return 0;
    int each = length < 5 ? 1 : 2, parts = (int)length / each;
    for (int i = 0; i < parts; i++) out[i] = (each == 1 ? digits[i] * 17 : digits[i * 2] * 16 + digits[i * 2 + 1]) / 255.0;
    if (parts == 3) out[3] = 1;
    return 1;
}

static double held(double v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

static const char *plain_number(const char *at, double *out) {
    static const double TENTHS[] = {1, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15};
    while (*at == ' ') at++;
    int minus = *at == '-', digits = 0, after = 0;
    uint64_t whole = 0;
    if (minus) at++;
    for (; *at >= '0' && *at <= '9'; at++, digits++) if (digits < 18) whole = whole * 10 + (uint64_t)(*at - '0'); else return NULL;
    if (*at == '.')
        for (at++; *at >= '0' && *at <= '9'; at++) {
            if (digits >= 15) continue;
            whole = whole * 10 + (uint64_t)(*at - '0');
            digits++;
            after++;
        }
    if (!digits || whole >> 53 || *at == 'e' || *at == 'E') return NULL;
    *out = (minus ? -1.0 : 1.0) * ((double)whole / TENTHS[after]);
    while (*at == ' ') at++;
    return at;
}

static int read_color(const char *text, size_t length, double *out) {
    if (text[0] == '#') return read_hex(text + 1, length - 1, out);
    if (strncmp(text, "rgb", 3)) return 0;
    const char *at = text + (text[3] == 'a' ? 4 : 3);
    if (*at++ != '(') return 0;
    int count = 0;
    for (; count < 4; count++) {
        if (!(at = plain_number(at, &out[count]))) return 0;
        out[count] = held(count < 3 ? out[count] / 255.0 : out[count]);
        if (*at != ',') {
            count++;
            break;
        }
        at++;
    }
    if (count < 3 || at[0] != ')' || at[1]) return 0;
    if (count == 3) out[3] = 1;
    return 1;
}

static JSValue record_color(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfRecorder *r = recorder(ctx);
    double rgba[4];
    uint32_t id, which;
    size_t length;
    if (argc < 3 || !pen_of(ctx, r, argv[0], &id) || JS_ToUint32(ctx, &which, argv[1])) return JS_EXCEPTION;
    const char *text = JS_ToCStringLen(ctx, &length, argv[2]);
    if (!text) return JS_EXCEPTION;
    int known = read_color(text, length, rgba);
    JS_FreeCString(ctx, text);
    if (!known) return JS_FALSE;
    double *to = command(r, id, COLOR, 5);
    if (!to) return JS_ThrowOutOfMemory(ctx);
    to[0] = which;
    memcpy(to + 1, rgba, sizeof rgba);
    return JS_TRUE;
}

static JSValue plain_color(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    double rgba[4];
    size_t length;
    const char *text = argc > 0 ? JS_ToCStringLen(ctx, &length, argv[0]) : NULL;
    if (!text) return JS_EXCEPTION;
    int known = read_color(text, length, rgba);
    JS_FreeCString(ctx, text);
    if (!known) return JS_NULL;
    JSValue list = JS_NewArray(ctx);
    for (uint32_t i = 0; i < 4; i++) JS_SetPropertyUint32(ctx, list, i, JS_NewFloat64(ctx, rgba[i]));
    return list;
}

static JSValue collect(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    (void)self, (void)argc, (void)argv;
    JS_RunGC(JS_GetRuntime(ctx));
    return JS_UNDEFINED;
}

static JSValue flush_pens(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) { return send(ctx, recorder(ctx)); }

static JSValue make_pen(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfRecorder *r = recorder(ctx);
    uint32_t id;
    if (argc < 1 || JS_ToUint32(ctx, &id, argv[0])) return JS_EXCEPTION;
    Pen *pen = js_mallocz(ctx, sizeof *pen);
    if (!pen) return JS_EXCEPTION;
    pen->id = id;
    JSValue v = JS_NewObjectClass(ctx, (int)r->pen_class);
    if (JS_IsException(v)) js_free(ctx, pen);
    else JS_SetOpaque(v, pen);
    return v;
}

static void free_pen(JSRuntime *rt, JSValueConst v) {
    JSClassID id;
    js_free_rt(rt, JS_GetAnyOpaque(v, &id));
}

static void free_path(JSRuntime *rt, JSValueConst v) {
    JSClassID id;
    Numbers *path = JS_GetAnyOpaque(v, &id);
    if (path) js_free_rt(rt, path->at);
    js_free_rt(rt, path);
}

static void free_token(JSRuntime *rt, JSValueConst v) {
    JSClassID id;
    Token *token = JS_GetAnyOpaque(v, &id);
    if (!token) return;
    token->recorder->dead[token->recorder->dead_count++] = token->id;
    js_free_rt(rt, token);
}

static int make_token_room(BfRecorder *r) {
    if (r->token_count < r->dead_room) return 1;
    size_t room = r->dead_room ? r->dead_room * 2 : 64;
    uint32_t *dead = realloc(r->dead, room * sizeof *dead);
    if (!dead) return 0;
    r->dead = dead;
    r->dead_room = room;
    return 1;
}

static JSValue make_token(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfRecorder *r = recorder(ctx);
    uint32_t id;
    if (argc < 1 || JS_ToUint32(ctx, &id, argv[0])) return JS_EXCEPTION;
    if (!make_token_room(r)) return JS_ThrowOutOfMemory(ctx);
    Token *token = js_malloc(ctx, sizeof *token);
    if (!token) return JS_EXCEPTION;
    *token = (Token){r, id};
    JSValue v = JS_NewObjectClass(ctx, (int)r->token_class);
    if (JS_IsException(v)) js_free(ctx, token);
    else {
        JS_SetOpaque(v, token);
        r->token_count++;
    }
    return v;
}

static JSValue take_dead(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfRecorder *r = recorder(ctx);
    JSValue list = JS_NewArray(ctx);
    if (JS_IsException(list)) return list;
    size_t count = r->dead_count;
    for (size_t i = 0; i < count; i++) JS_SetPropertyUint32(ctx, list, (uint32_t)i, JS_NewUint32(ctx, r->dead[i]));
    r->dead_count -= count;
    memmove(r->dead, r->dead + count, r->dead_count * sizeof *r->dead);
    r->token_count -= count;
    return list;
}

static JSValue make_path(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfRecorder *r = recorder(ctx);
    Numbers *path = js_mallocz(ctx, sizeof *path);
    if (!path) return JS_EXCEPTION;
    JSValue v = JS_NewObjectClass(ctx, (int)r->path_class);
    if (JS_IsException(v)) js_free(ctx, path);
    else JS_SetOpaque(v, path);
    return v;
}

static JSValue extend_path(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfRecorder *r = recorder(ctx);
    size_t bytes = 0, count = 0;
    Numbers *path = argc > 1 ? JS_GetOpaque(argv[0], r->path_class) : NULL;
    if (!path) return JS_ThrowTypeError(ctx, "this is not a Path2D");
    Numbers *other = JS_GetOpaque(argv[1], r->path_class);
    const uint8_t *from = other ? (const uint8_t *)other->at : view_bytes(ctx, argv[1], &bytes);
    count = other ? other->count : bytes / sizeof(double);
    if (!count) return JS_UNDEFINED;
    if (!from) return JS_ThrowTypeError(ctx, "the path has no numbers");
    if (path->count + count > MOST_TRACE) return JS_ThrowRangeError(ctx, "a Path2D has too many parts");
    if (!make_room(r, path, count)) return JS_ThrowOutOfMemory(ctx);
    memcpy(path->at + path->count, path == other ? (const uint8_t *)path->at : from, count * sizeof(double));
    path->count += count;
    return JS_UNDEFINED;
}

static JSValue path_numbers(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfRecorder *r = recorder(ctx);
    double numbers[16];
    uint32_t op;
    if (argc < 2 || argc > 18 || JS_ToUint32(ctx, &op, argv[1])) return JS_ThrowTypeError(ctx, "the path command is not complete");
    int count = argc - 2;
    for (int i = 0; i < count; i++) if (JS_ToFloat64(ctx, &numbers[i], argv[i + 2])) return JS_EXCEPTION;
    Numbers *path = JS_GetOpaque(argv[0], r->path_class);
    if (!path) return JS_ThrowTypeError(ctx, "this is not a Path2D");
    double *to = path_command(ctx, path, (int)op, (size_t)count);
    if (!to) return JS_EXCEPTION;
    if (count) memcpy(to, numbers, (size_t)count * sizeof *to);
    return JS_UNDEFINED;
}

static uint8_t *put_u32(uint8_t *to, uint32_t v) {
    for (int i = 0; i < 4; i++) *to++ = (uint8_t)(v >> (24 - i * 8));
    return to;
}

static uint32_t checksum(const uint8_t *from, size_t length) {
    static uint32_t table[256];
    if (!table[1]) for (uint32_t i = 0; i < 256; i++) {
        uint32_t v = i;
        for (int k = 0; k < 8; k++) v = v & 1 ? 0xEDB88320u ^ v >> 1 : v >> 1;
        table[i] = v;
    }
    uint32_t sum = ~0u;
    for (size_t i = 0; i < length; i++) sum = table[(sum ^ from[i]) & 255] ^ sum >> 8;
    return ~sum;
}

static uint8_t *put_chunk(uint8_t *to, const char *name, size_t length) {
    put_u32(to, (uint32_t)length);
    memcpy(to + 4, name, 4);
    return put_u32(to + 8 + length, checksum(to + 4, length + 4));
}

static void *resize_png(JSRuntime *rt, void *opaque, void *p, size_t size) {
    if (size) return js_realloc_rt(rt, p, size);
    js_free_rt(rt, p);
    return NULL;
}

static JSValue make_png(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    uint32_t w, h;
    size_t length;
    if (argc < 3 || JS_ToUint32(ctx, &w, argv[1]) || JS_ToUint32(ctx, &h, argv[2])) return JS_ThrowTypeError(ctx, "a PNG needs pixels and a size");
    const uint8_t *from = view_bytes(ctx, argv[0], &length);
    if (!from || !w || !h || w > 65535 || h > 65535 || length / 4 / w < h) return JS_ThrowTypeError(ctx, "a PNG needs pixels and a size");
    size_t row = (size_t)w * 4, raw = (row + 1) * h, blocks = (raw + 65534) / 65535, packed = raw + blocks * 5 + 6;
    if (packed > 0x7fffffff) return JS_ThrowRangeError(ctx, "the picture is too large for a PNG");
    uint8_t *out = js_malloc(ctx, packed + 57), *plain = out ? js_malloc(ctx, raw) : NULL;
    if (!out || !plain) {
        js_free(ctx, out);
        return JS_EXCEPTION;
    }
    uint32_t low = 1, high = 0;
    for (uint32_t y = 0; y < h; y++) {
        plain[y * (row + 1)] = 0;
        memcpy(plain + y * (row + 1) + 1, from + y * row, row);
    }
    for (size_t i = 0; i < raw;) {
        size_t stop = raw - i > 5552 ? i + 5552 : raw;
        for (; i < stop; i++) high += low += plain[i];
        low %= 65521;
        high %= 65521;
    }
    memcpy(out, "\x89PNG\r\n\x1a\n", 8);
    uint8_t *head = out + 8;
    put_u32(put_u32(head + 8, w), h);
    memcpy(head + 16, "\x08\x06\0\0\0", 5);
    uint8_t *body = put_chunk(head, "IHDR", 13), *to = body + 8;
    *to++ = 0x78;
    *to++ = 0x01;
    for (size_t at = 0; at < raw;) {
        size_t n = raw - at > 65535 ? 65535 : raw - at;
        *to++ = at + n == raw;
        *to++ = (uint8_t)n;
        *to++ = (uint8_t)(n >> 8);
        *to++ = (uint8_t)~n;
        *to++ = (uint8_t)(~n >> 8);
        memcpy(to, plain + at, n);
        to += n;
        at += n;
    }
    put_u32(to, high << 16 | low);
    js_free(ctx, plain);
    uint8_t *end = put_chunk(put_chunk(body, "IDAT", packed), "IEND", 0);
    return JS_NewArrayBuffer(ctx, out, (size_t)(end - out), 0, resize_png, NULL, false);
}

static JSValue define_class(JSContext *ctx, JSClassID *id, const char *name, JSClassFinalizer *finalizer, int on_path) {
    JSRuntime *rt = JS_GetRuntime(ctx);
    JSClassDef def = {name, .finalizer = finalizer};
    JS_NewClassID(rt, id);
    JS_NewClass(rt, *id, &def);
    JSValue proto = JS_NewObject(ctx);
    for (int i = 0; i < METHOD_COUNT; i++)
        if (!on_path || METHODS[i].on_path)
            JS_SetPropertyStr(ctx, proto, METHODS[i].name, JS_NewCFunctionMagic(ctx, run_method, METHODS[i].name, METHODS[i].needed, JS_CFUNC_generic_magic, i));
    JS_SetClassProto(ctx, *id, JS_DupValue(ctx, proto));
    return proto;
}

BfRecorder *bfscript_recorder_open(JSContext *ctx, JSValueConst bf) {
    BfRecorder *r = calloc(1, sizeof *r);
    if (!r) return NULL;
    r->ctx = ctx;
    JSValue pen = define_class(ctx, &r->pen_class, "CanvasRenderingContext2D", free_pen, 0);
    for (int i = 0; i < 4; i++) JS_SetPropertyStr(ctx, pen, PAINTERS[i].name, JS_NewCFunctionMagic(ctx, run_painter, PAINTERS[i].name, 0, JS_CFUNC_generic_magic, i));
    JS_SetPropertyStr(ctx, bf, "penPrototype", pen);
    JS_SetPropertyStr(ctx, bf, "pathPrototype", define_class(ctx, &r->path_class, "Path2D", free_path, 1));
    JSClassDef token = {"CanvasToken", .finalizer = free_token};
    JS_NewClassID(JS_GetRuntime(ctx), &r->token_class);
    JS_NewClass(JS_GetRuntime(ctx), r->token_class, &token);
    static const struct { const char *name; JSCFunction *run; int length; } TOOLS[] = {
        {"makeToken", make_token, 1}, {"takeDead", take_dead, 0},
        {"makePen", make_pen, 1}, {"makePath", make_path, 0}, {"extendPath", extend_path, 2}, {"pathNumbers", path_numbers, 2}, {"record", record, 2}, {"recordBytes", record_bytes, 3},
        {"recordColor", record_color, 3}, {"plainColor", plain_color, 1}, {"flushPens", flush_pens, 0}, {"collect", collect, 0}, {"png", make_png, 3},
    };
    for (size_t i = 0; i < sizeof TOOLS / sizeof TOOLS[0]; i++) JS_SetPropertyStr(ctx, bf, TOOLS[i].name, JS_NewCFunction(ctx, TOOLS[i].run, TOOLS[i].name, TOOLS[i].length));
    return r;
}

void bfscript_recorder_empty(BfRecorder *r) {
    if (!r) return;
    JSRuntime *rt = JS_GetRuntime(r->ctx);
    js_free_rt(rt, r->ops.at);
    js_free_rt(rt, r->bytes);
    r->ops = (Numbers){0};
    r->bytes = NULL;
    r->byte_count = r->byte_room = 0;
}

void bfscript_recorder_close(BfRecorder *r) {
    if (!r) return;
    while (r->stills) {
        Still *s = r->stills;
        r->stills = s->next;
        free(s->pixels);
        free(s);
    }
    free(r->dead);
    free(r);
}

size_t bfscript_recorder_size(const BfRecorder *r, uint32_t part) { return !r ? 0 : part ? r->byte_count : r->ops.count * sizeof(double); }

void bfscript_recorder_copy(const BfRecorder *r, uint32_t part, uint8_t *out, size_t length) {
    size_t size = bfscript_recorder_size(r, part);
    if (size > length) size = length;
    if (size) memcpy(out, part ? r->bytes : (const uint8_t *)r->ops.at, size);
}

static Still *find_still(BfRecorder *r, size_t bytes) {
    int idle = 0;
    for (Still *s = r->stills; s; s = s->next) if (!s->refs && s->bytes == bytes) return s;
    for (Still **at = &r->stills; *at;) {
        Still *s = *at;
        if (s->refs || ++idle < IDLE_STILLS) {
            at = &s->next;
            continue;
        }
        *at = s->next;
        free(s->pixels);
        free(s);
    }
    Still *s = calloc(1, sizeof *s);
    if (!s || !(s->pixels = malloc(bytes ? bytes : 1))) {
        free(s);
        return NULL;
    }
    s->bytes = bytes;
    s->next = r->stills;
    r->stills = s;
    return s;
}

uint64_t bfscript_still_make(BfRecorder *r, uint32_t width, uint32_t height, const uint8_t *pixels, size_t length) {
    if (!r || length != (size_t)width * height * 4) return 0;
    Still *s = find_still(r, length);
    if (!s) return 0;
    if (length) memcpy(s->pixels, pixels, length);
    s->width = width;
    s->height = height;
    s->refs = 1;
    return (uint64_t)(uintptr_t)s;
}

static Still *still_of(uint64_t still) { return (Still *)(uintptr_t)still; }

void bfscript_still_hold(uint64_t still) { still_of(still)->refs++; }
void bfscript_still_drop(uint64_t still) { still_of(still)->refs--; }
uint64_t bfscript_still_size(uint64_t still) { return (uint64_t)still_of(still)->width << 32 | still_of(still)->height; }

void bfscript_still_copy(uint64_t still, uint8_t *out, size_t length) {
    Still *s = still_of(still);
    memcpy(out, s->pixels, length < s->bytes ? length : s->bytes);
}
