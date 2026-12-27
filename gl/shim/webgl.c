#include "webgl.h"
#include "platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define EGL_EGL_PROTOTYPES 0
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <EGL/eglext_angle.h>
#include <GLES3/gl3.h>

#ifndef GL_PACK_REVERSE_ROW_ORDER_ANGLE
#define GL_PACK_REVERSE_ROW_ORDER_ANGLE 0x93A4
#endif
#define GL_REQUESTABLE_EXTENSIONS_ANGLE 0x93A8
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#define UNPACK_FLIP_Y_WEBGL 0x9240
#define UNPACK_PREMULTIPLY_ALPHA_WEBGL 0x9241
#define UNPACK_COLORSPACE_CONVERSION_WEBGL 0x9243
#define WEBGL_BACK 0x0405
#define GL_CONTEXT_LOST_ANGLE 0x0507
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#define GL_HALF_FLOAT_OES 0x8D61
#define GL_SRGB_EXT 0x8C40
#define GL_SRGB_ALPHA_EXT 0x8C42
#define UNMASKED_VENDOR_WEBGL 0x9245
#define UNMASKED_RENDERER_WEBGL 0x9246
#define GL_DEBUG_OUTPUT_ANGLE 0x92E0
#define GL_DEBUG_OUTPUT_SYNCHRONOUS_ANGLE 0x8242
#define GL_DEBUG_TYPE_ERROR_ANGLE 0x824C
#ifndef EGL_CONTEXT_CLIENT_ARRAYS_ENABLED_ANGLE
#define EGL_CONTEXT_CLIENT_ARRAYS_ENABLED_ANGLE 0x3452
#endif

enum { PROGRAM_CACHE_BYTES = 32 * 1024 * 1024 };
enum { LARGEST_SIDE = 8192, MOST_PIXELS = 16777216, MOST_CONTEXTS = 16, LARGEST_UPLOAD_SIDE = 16384, MOST_NUMBERS = 65536, MOST_NOTES = 40, RING = 3 };
static const uint64_t MOST_GPU_BYTES = 2147483648ull, OBJECT_BYTES = 8192;
#ifndef EGL_CONTEXT_WEBGL_COMPATIBILITY_ANGLE
#define EGL_CONTEXT_WEBGL_COMPATIBILITY_ANGLE 0x33AC
#endif
#ifndef EGL_CONTEXT_OPENGL_BACKWARDS_COMPATIBLE_ANGLE
#define EGL_CONTEXT_OPENGL_BACKWARDS_COMPATIBLE_ANGLE 0x3483
#endif
#ifndef EGL_ROBUST_RESOURCE_INITIALIZATION_ANGLE
#define EGL_ROBUST_RESOURCE_INITIALIZATION_ANGLE 0x3453
#endif

#define EGL_LIST(X) \
    X(PFNEGLINITIALIZEPROC, eglInitialize) X(PFNEGLCHOOSECONFIGPROC, eglChooseConfig) \
    X(PFNEGLCREATECONTEXTPROC, eglCreateContext) \
    X(PFNEGLMAKECURRENTPROC, eglMakeCurrent) X(PFNEGLDESTROYCONTEXTPROC, eglDestroyContext) \
    X(PFNEGLGETERRORPROC, eglGetError) X(PFNEGLGETPLATFORMDISPLAYEXTPROC, eglGetPlatformDisplayEXT)

#define GL_LIST(X) \
    X(ActiveTexture) X(AttachShader) X(BindAttribLocation) X(BindBuffer) X(BindBufferBase) X(BindBufferRange) X(BindFramebuffer) \
    X(BindRenderbuffer) X(BindTexture) X(BindVertexArray) X(BlendColor) X(BlendEquation) X(BlendEquationSeparate) X(BlendFunc) \
    X(BlendFuncSeparate) X(BlitFramebuffer) X(BufferData) X(BufferSubData) X(CheckFramebufferStatus) X(Clear) X(ClearBufferfv) \
    X(ClearBufferiv) X(ClearBufferuiv) X(ClearColor) X(ClearDepthf) X(ClearStencil) X(ColorMask) X(CompileShader) \
    X(CompressedTexImage2D) X(CompressedTexSubImage2D) X(CompressedTexImage3D) X(CompressedTexSubImage3D) \
    X(CopyTexSubImage2D) X(CopyTexSubImage3D) X(CreateProgram) X(CreateShader) X(CullFace) X(DeleteBuffers) X(DeleteFramebuffers) \
    X(DeleteProgram) X(DeleteRenderbuffers) X(DeleteShader) X(DeleteTextures) X(DeleteVertexArrays) X(DepthFunc) X(DepthMask) \
    X(DepthRangef) X(DetachShader) X(Disable) X(DisableVertexAttribArray) X(DrawArrays) X(DrawArraysInstanced) X(DrawBuffers) \
    X(DrawElements) X(DrawElementsInstanced) X(Enable) X(EnableVertexAttribArray) X(Finish) X(Flush) X(FramebufferRenderbuffer) \
    X(FramebufferTexture2D) X(FramebufferTextureLayer) X(FrontFace) X(GenBuffers) X(GenFramebuffers) X(GenRenderbuffers) \
    X(GenTextures) X(GenVertexArrays) X(GenerateMipmap) X(GetActiveAttrib) X(GetActiveUniform) X(GetAttribLocation) X(GetError) \
    X(GetFloatv) X(GetIntegerv) X(GetProgramInfoLog) X(GetProgramiv) X(GetShaderInfoLog) X(GetShaderPrecisionFormat) \
    X(GetShaderSource) X(GetShaderiv) X(GetString) X(GetUniformBlockIndex) X(GetUniformLocation) X(InvalidateFramebuffer) \
    X(LineWidth) X(LinkProgram) X(MapBufferRange) X(PixelStorei) X(PolygonOffset) X(ReadBuffer) X(ReadPixels) \
    X(RenderbufferStorage) X(RenderbufferStorageMultisample) X(Scissor) X(ShaderSource) X(StencilFunc) X(StencilFuncSeparate) \
    X(StencilMask) X(StencilMaskSeparate) X(StencilOp) X(StencilOpSeparate) X(TexImage2D) X(TexImage3D) X(TexParameterf) \
    X(TexParameteri) X(TexStorage2D) X(TexStorage3D) X(TexSubImage2D) X(TexSubImage3D) X(Uniform1f) X(Uniform2f) X(Uniform3f) \
    X(Uniform4f) X(Uniform1i) X(Uniform2i) X(Uniform3i) X(Uniform4i) X(Uniform1ui) X(Uniform2ui) X(Uniform3ui) X(Uniform4ui) \
    X(Uniform1fv) X(Uniform2fv) X(Uniform3fv) X(Uniform4fv) X(Uniform1iv) X(Uniform2iv) X(Uniform3iv) X(Uniform4iv) \
    X(Uniform1uiv) X(Uniform2uiv) X(Uniform3uiv) X(Uniform4uiv) X(UniformBlockBinding) X(UniformMatrix2fv) X(UniformMatrix3fv) \
    X(UniformMatrix4fv) X(UnmapBuffer) X(UseProgram) X(ValidateProgram) X(VertexAttrib1fv) X(VertexAttrib2fv) X(VertexAttrib3fv) \
    X(VertexAttrib4fv) X(VertexAttribDivisor) X(VertexAttribIPointer) X(VertexAttribPointer) X(Viewport) \
    X(CopyTexImage2D) X(GetAttachedShaders) X(GetBufferParameteriv) X(GetFramebufferAttachmentParameteriv) \
    X(GetRenderbufferParameteriv) X(GetTexParameterfv) X(GetTexParameteriv) X(GetUniformfv) X(GetUniformiv) X(GetUniformuiv) \
    X(GetVertexAttribPointerv) X(GetVertexAttribfv) X(GetVertexAttribiv) X(Hint) X(IsBuffer) X(IsEnabled) X(IsFramebuffer) \
    X(IsProgram) X(IsRenderbuffer) X(IsShader) X(IsTexture) X(IsVertexArray) X(SampleCoverage)

#define FIRST_LIST(X) \
    X(BindVertexArray, OES) X(BlitFramebuffer, ANGLE) X(DeleteVertexArrays, OES) X(DrawArraysInstanced, ANGLE) X(DrawBuffers, EXT) \
    X(DrawElementsInstanced, ANGLE) X(GenVertexArrays, OES) X(IsVertexArray, OES) X(MapBufferRange, EXT) \
    X(RenderbufferStorageMultisample, ANGLE) X(UnmapBuffer, OES) X(VertexAttribDivisor, ANGLE)

#define DECLARE_EGL(type, name) static type p_##name;
#define DECLARE_GL(name) static __typeof__(gl##name) *p_##name;
#define DECLARE_FIRST(name, suffix) static __typeof__(gl##name) *first_##name;
#define FOR(g, name) ((g)->first ? first_##name : p_##name)
EGL_LIST(DECLARE_EGL)
GL_LIST(DECLARE_GL)
FIRST_LIST(DECLARE_FIRST)
static PFNEGLGETPROCADDRESSPROC p_eglGetProcAddress;
typedef void (GL_APIENTRY *DebugMessage)(GLenum, GLenum, GLuint, GLenum, GLsizei, const GLchar *, const void *);
static void (GL_APIENTRY *p_RequestExtension)(const GLchar *);
static void (GL_APIENTRY *p_DebugMessageCallback)(DebugMessage, const void *);

enum Kind { BUFFER, TEXTURE, PROGRAM, SHADER, FRAMEBUFFER, RENDERBUFFER, VERTEX_ARRAY, KINDS };
static const char *const KIND_NAMES[KINDS] = {"WebGLBuffer", "WebGLTexture", "WebGLProgram", "WebGLShader", "WebGLFramebuffer", "WebGLRenderbuffer", "WebGLVertexArrayObject"};

typedef struct BfGl BfGl;
typedef struct Frame Frame;
typedef struct Thing Thing;
enum { EXTENSION_ROOM = 40 };

struct Frame {
    uint8_t *pixels;
    int width, height, refs, opaque, premultiplied;
    Frame *next;
};

typedef struct { GLuint buffer; size_t bytes; Frame *frame; } Reading;
typedef struct { enum Kind kind; GLuint id; uint32_t slot; uint64_t bytes; } Charge;

struct Thing {
    BfGl *g;
    GLuint id;
    enum Kind kind;
    JSValue self;
    Thing *before, *next;
};

struct BfGl {
    BfGlHost *host;
    uint64_t node;
    int first, sizes_rgba, sizes_rgb;
    JSValue extensions[EXTENSION_ROOM];
    Thing *things;
    EGLContext context;
    int width, height, samples, alpha, depth, stencil, premultiplied, antialias, preserve;
    GLuint draw_fbo, resolve_fbo, color_rb, depth_rb, resolve_rb;
    GLuint draw_binding, read_binding;
    int flip_y, premultiply, colorspace;
    int drawn, touched, presented, bad_shader;
    int alignment, row_length, skip_rows, skip_pixels, image_height, skip_images;
    int pack_alignment, pack_row_length, pack_skip_rows, pack_skip_pixels;
    GLenum error;
    char message[400];
    Charge *charges;
    size_t charge_count, charge_room;
    Reading ring[RING];
    unsigned ring_at;
    Frame *last;
    BfGl *next;
};

struct BfGlHost {
    JSContext *ctx;
    JSValueConst bf;
    JSClassID context_class, first_class, location_class, kind_class[KINDS];
    BfGl *contexts, *current;
    Frame *frames;
    uint64_t gpu_bytes;
    int count, holding, notes, lost, registered;
};

static PlatformLock gpu = PLATFORM_LOCK_INIT;
static EGLDisplay display;
static EGLConfig config;
static int slow_gpu, prefer_warp, keeps_programs;
static PathChar chosen_folder[1024];

static void hold(BfGlHost *h) {
    if (h->holding) return;
    lock_on(&gpu);
    h->holding = 1;
}

static void make_current(BfGl *g) {
    hold(g->host);
    if (g->host->current == g) return;
    p_eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, g->context);
    g->host->current = g;
}

void bfgl_rest(BfGlHost *h) {
    if (!h || !h->holding) return;
    if (h->current) p_eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    h->current = NULL;
    h->holding = 0;
    lock_off(&gpu);
}

static void note(BfGlHost *h, const char *severity, const char *code, const char *message) {
    JSContext *ctx = h->ctx;
    if (h->notes++ >= MOST_NOTES) return;
    JSValue f = JS_GetPropertyStr(ctx, h->bf, "report");
    JSValue args[3] = {JS_NewString(ctx, severity), JS_NewString(ctx, code), JS_NewString(ctx, message)};
    JS_FreeValue(ctx, JS_Call(ctx, f, h->bf, 3, (JSValueConst *)args));
    for (int i = 0; i < 3; i++) JS_FreeValue(ctx, args[i]);
    JS_FreeValue(ctx, f);
}

typedef struct { BfGl *g; JSContext *ctx; int argc; JSValueConst *argv; JSValueConst self; const char *method; } Call;
typedef struct { const uint8_t *data; size_t bytes; size_t element; } View;
#define FN(name) static JSValue w_##name(Call *c)
#define DONE return JS_UNDEFINED

static JSValueConst arg(Call *c, int i) { return i < c->argc ? c->argv[i] : JS_UNDEFINED; }
static int is_simple(JSValueConst v) { return JS_IsNumber(v) || JS_IsBool(v) || JS_IsString(v); }
static int I(Call *c, int i) {
    int64_t v = 0;
    if (is_simple(arg(c, i))) JS_ToInt64(c->ctx, &v, c->argv[i]);
    return (int)v;
}
static double D(Call *c, int i) {
    double v = 0;
    if (is_simple(arg(c, i))) JS_ToFloat64(c->ctx, &v, c->argv[i]);
    return v;
}
static int64_t offset_of(Call *c, int i) {
    double v = D(c, i);
    return v >= 0 && v < 9007199254740992.0 ? (int64_t)v : -1;
}
static GLfloat F(Call *c, int i) { return (GLfloat)D(c, i); }
static const char *text_of(Call *c, int i, size_t *length) {
    const char *text = JS_ToCStringLen(c->ctx, length, arg(c, i));
    make_current(c->g);
    return text;
}
static int B(Call *c, int i) { return i < c->argc && JS_ToBool(c->ctx, c->argv[i]) > 0; }
static int absent(JSValueConst v) { return JS_IsNull(v) || JS_IsUndefined(v); }

static void refuse(Call *c, const char *reason) {
    char text[300];
    if (!c->g->error) c->g->error = GL_INVALID_OPERATION;
    snprintf(text, sizeof text, "WebGL %s: INVALID_OPERATION. %s", c->method, reason);
    note(c->g->host, "warning", "webgl-error", text);
}

static Thing *thing_of(Call *c, int i, enum Kind kind) { return JS_GetOpaque(arg(c, i), c->g->host->kind_class[kind]); }

static GLuint id_of(Call *c, int i, enum Kind kind) {
    Thing *thing = thing_of(c, i, kind);
    if (!thing || thing->g == c->g) return thing ? thing->id : 0;
    refuse(c, "The object belongs to another canvas");
    return 0;
}

static void forget_id(Call *c, int i, enum Kind kind) {
    uint64_t *bytes = &c->g->host->gpu_bytes;
    thing_of(c, i, kind)->id = 0;
    *bytes -= *bytes < OBJECT_BYTES ? *bytes : OBJECT_BYTES;
}

static void unlink_thing(Thing *thing) {
    if (!thing->g) return;
    if (thing->before) thing->before->next = thing->next;
    else thing->g->things = thing->next;
    if (thing->next) thing->next->before = thing->before;
}

static void free_thing(JSRuntime *rt, JSValueConst v) {
    JSClassID id;
    Thing *thing = JS_GetAnyOpaque(v, &id);
    if (thing) unlink_thing(thing);
    free(thing);
}

static JSValue wrap(Call *c, enum Kind kind, GLuint id) {
    BfGl *g = c->g;
    Thing *thing = calloc(1, sizeof *thing);
    if (!thing) return JS_ThrowOutOfMemory(c->ctx);
    JSValue v = JS_NewObjectClass(c->ctx, g->host->kind_class[kind]);
    if (JS_IsException(v)) {
        free(thing);
        return v;
    }
    *thing = (Thing){g, id, kind, v, NULL, g->things};
    if (g->things) g->things->before = thing;
    g->things = thing;
    JS_SetOpaque(v, thing);
    return v;
}

static JSValue object_of(Call *c, enum Kind kind, GLuint id) {
    if (!id) return JS_NULL;
    for (Thing *thing = c->g->things; thing; thing = thing->next)
        if (thing->kind == kind && thing->id == id) return JS_DupValue(c->ctx, thing->self);
    return wrap(c, kind, id);
}

static int view_of(JSContext *ctx, JSValueConst v, View *out) {
    size_t offset = 0, length = 0, element = 1, whole = 0;
    if (JS_IsArrayBuffer(v)) {
        out->data = JS_GetArrayBuffer(ctx, &whole, v);
        out->bytes = whole;
        out->element = 1;
        return 1;
    }
    if (JS_GetTypedArrayType(v) < 0) return 0;
    JSValue buffer = JS_GetTypedArrayBuffer(ctx, v, &offset, &length, &element);
    if (JS_IsException(buffer)) return 0;
    uint8_t *base = JS_GetArrayBuffer(ctx, &whole, buffer);
    JS_FreeValue(ctx, buffer);
    if (!base || offset > whole || length > whole - offset) {
        out->data = NULL;
        out->bytes = 0;
        out->element = element ? element : 1;
        return 1;
    }
    out->data = base + offset;
    out->bytes = length;
    out->element = element;
    return 1;
}

static int slice(Call *c, View *v, int offset_arg, int length_arg) {
    size_t offset = offset_arg < c->argc ? (size_t)(unsigned)I(c, offset_arg) * v->element : 0;
    size_t length = length_arg >= 0 && length_arg < c->argc ? (size_t)(unsigned)I(c, length_arg) * v->element : 0;
    if (offset > v->bytes || length > v->bytes - offset) return 0;
    v->data += offset;
    v->bytes = length ? length : v->bytes - offset;
    return 1;
}

static JSValue out_of_range(Call *c, const char *name) { return JS_ThrowRangeError(c->ctx, "WebGL %s: data is outside the array", name); }

static JSValue negative(Call *c, const char *name) { return JS_ThrowRangeError(c->ctx, "WebGL %s: the offset must be zero or more", name); }

static int bound(GLenum name) {
    GLint id = 0;
    p_GetIntegerv(name, &id);
    return id;
}

static void forget_charge(BfGl *g, enum Kind kind, GLuint id) {
    size_t kept = 0;
    for (size_t i = 0; i < g->charge_count; i++) {
        Charge *each = &g->charges[i];
        if (each->kind == kind && each->id == id) g->host->gpu_bytes -= each->bytes;
        else g->charges[kept++] = *each;
    }
    g->charge_count = kept;
}

static int charge(BfGl *g, enum Kind kind, GLuint id, uint32_t slot, uint64_t bytes) {
    BfGlHost *h = g->host;
    Charge *found = NULL;
    for (size_t i = 0; i < g->charge_count && !found; i++) {
        Charge *each = &g->charges[i];
        if (each->kind == kind && each->id == id && each->slot == slot) found = each;
    }
    uint64_t others = h->gpu_bytes - (found ? found->bytes : 0);
    if (bytes > MOST_GPU_BYTES || others + bytes > MOST_GPU_BYTES) return 0;
    if (!found) {
        if (g->charge_count == g->charge_room) {
            size_t room = g->charge_room ? g->charge_room * 2 : 64;
            Charge *more = realloc(g->charges, room * sizeof *more);
            if (!more) return 0;
            g->charges = more;
            g->charge_room = room;
        }
        found = &g->charges[g->charge_count++];
        *found = (Charge){kind, id, slot, 0};
    }
    h->gpu_bytes = others + bytes;
    found->bytes = bytes;
    return 1;
}

static JSValue too_heavy(Call *c) { return JS_ThrowRangeError(c->ctx, "WebGL: the film uses more than %d MB of GPU memory", (int)(MOST_GPU_BYTES >> 20)); }

static uint64_t texel_bytes(GLenum internal) {
    switch (internal) {
        case GL_R8: case GL_R8UI: case GL_R8I: case GL_R8_SNORM: case GL_LUMINANCE: case GL_ALPHA: case GL_RED: return 1;
        case GL_RGBA32F: case GL_RGB32F: case GL_RGBA32UI: case GL_RGBA32I: case GL_RGB32UI: case GL_RGB32I: return 16;
        case GL_RGBA16F: case GL_RGB16F: case GL_RG32F: case GL_RGBA16UI: case GL_RGBA16I: case GL_RG32UI: case GL_RG32I: case GL_DEPTH32F_STENCIL8: return 8;
        default: return 4;
    }
}

static uint64_t volume(int w, int h, int d) { return w > 0 && h > 0 && d > 0 ? (uint64_t)(unsigned)w * (uint64_t)(unsigned)h * (uint64_t)(unsigned)(d < 4096 ? d : 4096) : 0; }

static GLenum texture_binding(GLenum target) {
    switch (target) {
        case GL_TEXTURE_2D: return GL_TEXTURE_BINDING_2D;
        case GL_TEXTURE_3D: return GL_TEXTURE_BINDING_3D;
        case GL_TEXTURE_2D_ARRAY: return GL_TEXTURE_BINDING_2D_ARRAY;
        default: return GL_TEXTURE_BINDING_CUBE_MAP;
    }
}

static GLenum buffer_binding(GLenum target) {
    switch (target) {
        case GL_ELEMENT_ARRAY_BUFFER: return GL_ELEMENT_ARRAY_BUFFER_BINDING;
        case GL_UNIFORM_BUFFER: return GL_UNIFORM_BUFFER_BINDING;
        case GL_PIXEL_PACK_BUFFER: return GL_PIXEL_PACK_BUFFER_BINDING;
        case GL_PIXEL_UNPACK_BUFFER: return GL_PIXEL_UNPACK_BUFFER_BINDING;
        case GL_COPY_READ_BUFFER: return GL_COPY_READ_BUFFER_BINDING;
        case GL_COPY_WRITE_BUFFER: return GL_COPY_WRITE_BUFFER_BINDING;
        default: return GL_ARRAY_BUFFER_BINDING;
    }
}

static int charge_level(Call *c, GLenum target, int level, uint64_t bytes) {
    return charge(c->g, TEXTURE, bound(texture_binding(target)), (target & 0xffff) << 8 | (level & 0xff), bytes);
}

static JSValue object(Call *c, const char *const *keys, const int *values, int count) {
    JSValue o = JS_NewObject(c->ctx);
    for (int i = 0; i < count; i++) JS_SetPropertyStr(c->ctx, o, keys[i], JS_NewInt32(c->ctx, values[i]));
    return o;
}

static int prop_int(JSContext *ctx, JSValueConst o, const char *key) {
    int32_t n = 0;
    JSValue v = JS_GetPropertyStr(ctx, o, key);
    JS_ToInt32(ctx, &n, v);
    JS_FreeValue(ctx, v);
    return n;
}

#define E0(js, name) FN(js) { p_##name(); DONE; }
#define E1(js, name) FN(js) { p_##name(I(c, 0)); DONE; }
#define E2(js, name) FN(js) { p_##name(I(c, 0), I(c, 1)); DONE; }
#define E3(js, name) FN(js) { p_##name(I(c, 0), I(c, 1), I(c, 2)); DONE; }
#define E4(js, name) FN(js) { p_##name(I(c, 0), I(c, 1), I(c, 2), I(c, 3)); DONE; }

E1(activeTexture, ActiveTexture) E1(blendEquation, BlendEquation) E2(blendEquationSeparate, BlendEquationSeparate)
E2(blendFunc, BlendFunc) E4(blendFuncSeparate, BlendFuncSeparate) E1(clearStencil, ClearStencil)
E1(cullFace, CullFace) E1(depthFunc, DepthFunc) E1(disable, Disable) E1(disableVertexAttribArray, DisableVertexAttribArray)
E1(enable, Enable)
E1(enableVertexAttribArray, EnableVertexAttribArray) E0(finish, Finish) E0(flush, Flush) E1(frontFace, FrontFace)
E1(generateMipmap, GenerateMipmap)
E4(scissor, Scissor) E3(stencilFunc, StencilFunc)
E4(stencilFuncSeparate, StencilFuncSeparate) E1(stencilMask, StencilMask) E2(stencilMaskSeparate, StencilMaskSeparate)
E3(stencilOp, StencilOp) E4(stencilOpSeparate, StencilOpSeparate) E3(texParameteri, TexParameteri)
E2(hint, Hint)
E4(viewport, Viewport)

FN(depthMask) { p_DepthMask(B(c, 0)); DONE; }
FN(colorMask) { p_ColorMask(B(c, 0), B(c, 1), B(c, 2), B(c, 3)); DONE; }
FN(blendColor) { p_BlendColor(F(c, 0), F(c, 1), F(c, 2), F(c, 3)); DONE; }
FN(clearColor) { p_ClearColor(F(c, 0), F(c, 1), F(c, 2), F(c, 3)); DONE; }
FN(clearDepth) { p_ClearDepthf(F(c, 0)); DONE; }
FN(depthRange) { p_DepthRangef(F(c, 0), F(c, 1)); DONE; }
FN(vertexAttribDivisor) { FOR(c->g, VertexAttribDivisor)(I(c, 0), I(c, 1)); DONE; }
FN(sampleCoverage) { p_SampleCoverage(F(c, 0), B(c, 1)); DONE; }
FN(lineWidth) { p_LineWidth(F(c, 0)); DONE; }
FN(polygonOffset) { p_PolygonOffset(F(c, 0), F(c, 1)); DONE; }
FN(texParameterf) { p_TexParameterf(I(c, 0), I(c, 1), F(c, 2)); DONE; }
FN(renderbufferStorage) {
    if (!charge(c->g, RENDERBUFFER, bound(GL_RENDERBUFFER_BINDING), 0, volume(I(c, 2), I(c, 3), 1) * texel_bytes(I(c, 1)))) return too_heavy(c);
    GLenum format = I(c, 1);
    p_RenderbufferStorage(I(c, 0), c->g->first && format == GL_DEPTH_STENCIL ? GL_DEPTH24_STENCIL8 : format, I(c, 2), I(c, 3));
    DONE;
}
FN(renderbufferStorageMultisample) {
    uint64_t samples = I(c, 1) > 1 ? (uint64_t)I(c, 1) : 1;
    if (!charge(c->g, RENDERBUFFER, bound(GL_RENDERBUFFER_BINDING), 0, volume(I(c, 3), I(c, 4), 1) * texel_bytes(I(c, 2)) * (samples < 32 ? samples : 32))) return too_heavy(c);
    p_RenderbufferStorageMultisample(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4));
    DONE;
}
FN(texStorage2D) {
    uint64_t faces = I(c, 0) == GL_TEXTURE_CUBE_MAP ? 6 : 1;
    if (!charge_level(c, I(c, 0), 0, volume(I(c, 3), I(c, 4), 1) * texel_bytes(I(c, 2)) * faces * (I(c, 1) > 1 ? 4 : 3) / 3)) return too_heavy(c);
    p_TexStorage2D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4));
    DONE;
}
FN(texStorage3D) {
    if (!charge_level(c, I(c, 0), 0, volume(I(c, 3), I(c, 4), I(c, 5)) * texel_bytes(I(c, 2)) * (I(c, 1) > 1 ? 4 : 3) / 3)) return too_heavy(c);
    p_TexStorage3D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4), I(c, 5));
    DONE;
}

static void wipe(BfGl *g) {
    GLfloat color[4], depth_value;
    GLint stencil_value = bound(GL_STENCIL_CLEAR_VALUE);
    p_GetFloatv(GL_COLOR_CLEAR_VALUE, color);
    p_GetFloatv(GL_DEPTH_CLEAR_VALUE, &depth_value);
    GLint scissor = bound(GL_SCISSOR_TEST), colors[4], depth = bound(GL_DEPTH_WRITEMASK), front = bound(GL_STENCIL_WRITEMASK), back = bound(GL_STENCIL_BACK_WRITEMASK);
    p_GetIntegerv(GL_COLOR_WRITEMASK, colors);
    if (scissor) p_Disable(GL_SCISSOR_TEST);
    p_ColorMask(1, 1, 1, 1);
    p_DepthMask(1);
    p_StencilMask(0xffffffff);
    p_BindFramebuffer(GL_DRAW_FRAMEBUFFER, g->draw_fbo);
    p_ClearColor(0, 0, 0, 0);
    p_ClearDepthf(1);
    p_ClearStencil(0);
    p_Clear(GL_COLOR_BUFFER_BIT | (g->depth ? GL_DEPTH_BUFFER_BIT : 0) | (g->stencil ? GL_STENCIL_BUFFER_BIT : 0));
    p_ClearColor(color[0], color[1], color[2], color[3]);
    p_ClearDepthf(depth_value);
    p_ClearStencil(stencil_value);
    p_BindFramebuffer(GL_DRAW_FRAMEBUFFER, g->draw_binding ? g->draw_binding : g->draw_fbo);
    p_ColorMask(colors[0] != 0, colors[1] != 0, colors[2] != 0, colors[3] != 0);
    p_DepthMask(depth != 0);
    p_StencilMaskSeparate(GL_FRONT, (GLuint)front);
    p_StencilMaskSeparate(GL_BACK, (GLuint)back);
    if (scissor) p_Enable(GL_SCISSOR_TEST);
}

static void touch(BfGl *g) {
    if (g->draw_binding) return;
    if (g->presented && !g->preserve) wipe(g);
    g->presented = 0;
    g->touched = 1;
}

static void drawing(Call *c) {
    c->g->drawn = 1;
    touch(c->g);
}

FN(clear) { touch(c->g); p_Clear(I(c, 0)); DONE; }
FN(vertexAttribPointer) {
    int64_t at = offset_of(c, 5);
    if (at < 0) return negative(c, "vertexAttribPointer");
    p_VertexAttribPointer(I(c, 0), I(c, 1), I(c, 2), B(c, 3), I(c, 4), (void *)(intptr_t)at);
    DONE;
}
FN(vertexAttribIPointer) {
    int64_t at = offset_of(c, 4);
    if (at < 0) return negative(c, "vertexAttribIPointer");
    p_VertexAttribIPointer(I(c, 0), I(c, 1), I(c, 2), I(c, 3), (void *)(intptr_t)at);
    DONE;
}
FN(drawArrays) { drawing(c); p_DrawArrays(I(c, 0), I(c, 1), I(c, 2)); DONE; }
FN(drawArraysInstanced) { drawing(c); FOR(c->g, DrawArraysInstanced)(I(c, 0), I(c, 1), I(c, 2), I(c, 3)); DONE; }
FN(drawElements) {
    int64_t at = offset_of(c, 3);
    if (at < 0) return negative(c, "drawElements");
    drawing(c);
    p_DrawElements(I(c, 0), I(c, 1), I(c, 2), (void *)(intptr_t)at);
    DONE;
}
FN(drawElementsInstanced) {
    int64_t at = offset_of(c, 3);
    if (at < 0) return negative(c, "drawElementsInstanced");
    drawing(c);
    FOR(c->g, DrawElementsInstanced)(I(c, 0), I(c, 1), I(c, 2), (void *)(intptr_t)at, I(c, 4));
    DONE;
}

static int claim_object(BfGlHost *h) {
    if (h->gpu_bytes + OBJECT_BYTES > MOST_GPU_BYTES) return 0;
    h->gpu_bytes += OBJECT_BYTES;
    return 1;
}

#define CREATE(js, name, kind) FN(js) { GLuint id = 0; if (!claim_object(c->g->host)) return too_heavy(c); p_##name(1, &id); return wrap(c, kind, id); }
CREATE(createBuffer, GenBuffers, BUFFER)
CREATE(createTexture, GenTextures, TEXTURE)
CREATE(createFramebuffer, GenFramebuffers, FRAMEBUFFER)
CREATE(createRenderbuffer, GenRenderbuffers, RENDERBUFFER)
FN(createVertexArray) { GLuint id = 0; if (!claim_object(c->g->host)) return too_heavy(c); FOR(c->g, GenVertexArrays)(1, &id); return wrap(c, VERTEX_ARRAY, id); }
FN(createProgram) { if (!claim_object(c->g->host)) return too_heavy(c); return wrap(c, PROGRAM, p_CreateProgram()); }
FN(createShader) { if (!claim_object(c->g->host)) return too_heavy(c); return wrap(c, SHADER, p_CreateShader(I(c, 0))); }

#define DELETE_IDS(js, name, kind) FN(js) { GLuint id = id_of(c, 0, kind); if (id) { p_##name(1, &id); forget_charge(c->g, kind, id); forget_id(c, 0, kind); } DONE; }
DELETE_IDS(deleteBuffer, DeleteBuffers, BUFFER)
DELETE_IDS(deleteTexture, DeleteTextures, TEXTURE)
DELETE_IDS(deleteRenderbuffer, DeleteRenderbuffers, RENDERBUFFER)
FN(deleteVertexArray) { GLuint id = id_of(c, 0, VERTEX_ARRAY); if (id) { FOR(c->g, DeleteVertexArrays)(1, &id); forget_id(c, 0, VERTEX_ARRAY); } DONE; }
FN(deleteProgram) { GLuint id = id_of(c, 0, PROGRAM); if (id) { p_DeleteProgram(id); forget_id(c, 0, PROGRAM); } DONE; }
FN(deleteShader) { GLuint id = id_of(c, 0, SHADER); if (id) { p_DeleteShader(id); forget_charge(c->g, SHADER, id); forget_id(c, 0, SHADER); } DONE; }

static void bind_framebuffer(BfGl *g, GLenum target, GLuint id) {
    if (target != GL_READ_FRAMEBUFFER) g->draw_binding = id;
    if (target != GL_DRAW_FRAMEBUFFER) g->read_binding = id;
    p_BindFramebuffer(target, id ? id : g->draw_fbo);
}

static void resolve(BfGl *g) {
    if (!g->samples) return;
    GLboolean scissor;
    GLint value;
    p_GetIntegerv(GL_SCISSOR_TEST, &value);
    scissor = value != 0;
    if (scissor) p_Disable(GL_SCISSOR_TEST);
    p_BindFramebuffer(GL_READ_FRAMEBUFFER, g->draw_fbo);
    p_BindFramebuffer(GL_DRAW_FRAMEBUFFER, g->resolve_fbo);
    FOR(g, BlitFramebuffer)(0, 0, g->width, g->height, 0, 0, g->width, g->height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    if (scissor) p_Enable(GL_SCISSOR_TEST);
}

static void rebind(BfGl *g) {
    p_BindFramebuffer(GL_DRAW_FRAMEBUFFER, g->draw_binding ? g->draw_binding : g->draw_fbo);
    p_BindFramebuffer(GL_READ_FRAMEBUFFER, g->read_binding ? g->read_binding : g->draw_fbo);
}

static int begin_default_read(BfGl *g) {
    if (g->read_binding || !g->samples) return 0;
    resolve(g);
    p_BindFramebuffer(GL_DRAW_FRAMEBUFFER, g->draw_binding ? g->draw_binding : g->draw_fbo);
    p_BindFramebuffer(GL_READ_FRAMEBUFFER, g->resolve_fbo);
    return 1;
}

FN(bindFramebuffer) { bind_framebuffer(c->g, I(c, 0), id_of(c, 1, FRAMEBUFFER)); DONE; }
FN(deleteFramebuffer) {
    GLuint id = id_of(c, 0, FRAMEBUFFER);
    if (!id) DONE;
    if (c->g->draw_binding == id) bind_framebuffer(c->g, GL_DRAW_FRAMEBUFFER, 0);
    if (c->g->read_binding == id) bind_framebuffer(c->g, GL_READ_FRAMEBUFFER, 0);
    p_DeleteFramebuffers(1, &id);
    forget_id(c, 0, FRAMEBUFFER);
    DONE;
}
FN(checkFramebufferStatus) { return JS_NewInt32(c->ctx, p_CheckFramebufferStatus(I(c, 0))); }
static int owns_target(Call *c) {
    if (I(c, 0) == GL_READ_FRAMEBUFFER ? c->g->read_binding : c->g->draw_binding) return 1;
    refuse(c, "No framebuffer is bound, and the canvas itself cannot get attachments");
    return 0;
}
FN(framebufferTexture2D) { if (owns_target(c)) p_FramebufferTexture2D(I(c, 0), I(c, 1), I(c, 2), id_of(c, 3, TEXTURE), I(c, 4)); DONE; }
FN(framebufferTextureLayer) { if (owns_target(c)) p_FramebufferTextureLayer(I(c, 0), I(c, 1), id_of(c, 2, TEXTURE), I(c, 3), I(c, 4)); DONE; }
FN(framebufferRenderbuffer) { if (owns_target(c)) p_FramebufferRenderbuffer(I(c, 0), I(c, 1), I(c, 2), id_of(c, 3, RENDERBUFFER)); DONE; }
FN(blitFramebuffer) {
    touch(c->g);
    int swapped = begin_default_read(c->g);
    p_BlitFramebuffer(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4), I(c, 5), I(c, 6), I(c, 7), I(c, 8), I(c, 9));
    if (swapped) rebind(c->g);
    DONE;
}
FN(copyTexSubImage2D) {
    int swapped = begin_default_read(c->g);
    p_CopyTexSubImage2D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4), I(c, 5), I(c, 6), I(c, 7));
    if (swapped) rebind(c->g);
    DONE;
}
FN(copyTexImage2D) {
    if (!charge_level(c, I(c, 0), I(c, 1), volume(I(c, 5), I(c, 6), 1) * texel_bytes(I(c, 2)))) return too_heavy(c);
    int swapped = begin_default_read(c->g);
    p_CopyTexImage2D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4), I(c, 5), I(c, 6), I(c, 7));
    if (swapped) rebind(c->g);
    DONE;
}
FN(copyTexSubImage3D) {
    int swapped = begin_default_read(c->g);
    p_CopyTexSubImage3D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4), I(c, 5), I(c, 6), I(c, 7), I(c, 8));
    if (swapped) rebind(c->g);
    DONE;
}

static int enum_list(Call *c, int i, GLenum *out, int capacity) {
    int count = prop_int(c->ctx, arg(c, i), "length");
    if (count > capacity) count = capacity;
    for (int k = 0; k < count; k++) {
        int64_t v = 0;
        JSValue item = JS_GetPropertyUint32(c->ctx, arg(c, i), k);
        JS_ToInt64(c->ctx, &v, item);
        JS_FreeValue(c->ctx, item);
        out[k] = (GLenum)v;
    }
    make_current(c->g);
    return count;
}

FN(drawBuffers) {
    GLenum list[16];
    int n = enum_list(c, 0, list, 16);
    if (n < 0) return JS_ThrowTypeError(c->ctx, "WebGL drawBuffers needs a list");
    if (!c->g->draw_binding) for (int i = 0; i < n; i++) if (list[i] == WEBGL_BACK) list[i] = GL_COLOR_ATTACHMENT0;
    FOR(c->g, DrawBuffers)(n, list);
    DONE;
}
FN(readBuffer) {
    GLenum source = I(c, 0);
    p_ReadBuffer(!c->g->read_binding && source == WEBGL_BACK ? GL_COLOR_ATTACHMENT0 : source);
    DONE;
}
FN(invalidateFramebuffer) {
    GLenum target = I(c, 0), list[16];
    int n = enum_list(c, 1, list, 16);
    if (n < 0) return JS_ThrowTypeError(c->ctx, "WebGL invalidateFramebuffer needs a list");
    GLuint bound = target == GL_READ_FRAMEBUFFER ? c->g->read_binding : c->g->draw_binding;
    if (!bound) for (int i = 0; i < n; i++)
        list[i] = list[i] == GL_COLOR ? GL_COLOR_ATTACHMENT0 : list[i] == GL_DEPTH ? GL_DEPTH_ATTACHMENT : GL_STENCIL_ATTACHMENT;
    p_InvalidateFramebuffer(target, n, list);
    DONE;
}

FN(bindBuffer) { p_BindBuffer(I(c, 0), id_of(c, 1, BUFFER)); DONE; }
FN(bindBufferBase) { p_BindBufferBase(I(c, 0), I(c, 1), id_of(c, 2, BUFFER)); DONE; }
FN(bindBufferRange) { p_BindBufferRange(I(c, 0), I(c, 1), id_of(c, 2, BUFFER), (GLintptr)offset_of(c, 3), (GLsizeiptr)offset_of(c, 4)); DONE; }
FN(bindTexture) { p_BindTexture(I(c, 0), id_of(c, 1, TEXTURE)); DONE; }
FN(bindRenderbuffer) { p_BindRenderbuffer(I(c, 0), id_of(c, 1, RENDERBUFFER)); DONE; }
FN(bindVertexArray) { FOR(c->g, BindVertexArray)(id_of(c, 0, VERTEX_ARRAY)); DONE; }

FN(bufferData) {
    View v = {0};
    if (view_of(c->ctx, arg(c, 1), &v)) {
        if (!slice(c, &v, 3, 4)) return out_of_range(c, "bufferData");
        if (!charge(c->g, BUFFER, bound(buffer_binding(I(c, 0))), 0, v.bytes)) return too_heavy(c);
        p_BufferData(I(c, 0), (GLsizeiptr)v.bytes, v.data, I(c, 2));
    } else {
        int64_t bytes = offset_of(c, 1);
        if (bytes < 0 || JS_IsObject(arg(c, 1))) return JS_ThrowTypeError(c->ctx, "WebGL bufferData needs an array or a size");
        if (!charge(c->g, BUFFER, bound(buffer_binding(I(c, 0))), 0, (uint64_t)bytes)) return too_heavy(c);
        p_BufferData(I(c, 0), (GLsizeiptr)bytes, NULL, I(c, 2));
    }
    DONE;
}
static int replaces_all(GLenum target, int64_t at, size_t bytes) {
    GLint size = 0, usage = 0;
    if (at || !bytes) return 0;
    p_GetBufferParameteriv(target, GL_BUFFER_SIZE, &size);
    p_GetBufferParameteriv(target, GL_BUFFER_USAGE, &usage);
    return (size_t)size == bytes && usage == GL_STATIC_DRAW;
}
FN(bufferSubData) {
    View v = {0};
    if (!view_of(c->ctx, arg(c, 2), &v)) return JS_ThrowTypeError(c->ctx, "WebGL bufferSubData needs an array");
    if (!slice(c, &v, 3, 4)) return out_of_range(c, "bufferSubData");
    if (offset_of(c, 1) < 0) return negative(c, "bufferSubData");
    if (replaces_all(I(c, 0), offset_of(c, 1), v.bytes)) p_BufferData(I(c, 0), (GLsizeiptr)v.bytes, v.data, GL_DYNAMIC_DRAW);
    else p_BufferSubData(I(c, 0), (GLintptr)offset_of(c, 1), (GLsizeiptr)v.bytes, v.data);
    DONE;
}
FN(getBufferSubData) {
    View v = {0};
    if (!view_of(c->ctx, arg(c, 2), &v)) return JS_ThrowTypeError(c->ctx, "WebGL getBufferSubData needs an array");
    if (!slice(c, &v, 3, 4)) return out_of_range(c, "getBufferSubData");
    if (offset_of(c, 1) < 0) return negative(c, "getBufferSubData");
    if (!v.bytes) DONE;
    void *from = p_MapBufferRange(I(c, 0), (GLintptr)offset_of(c, 1), (GLsizeiptr)v.bytes, GL_MAP_READ_BIT);
    if (from) {
        memcpy((void *)v.data, from, v.bytes);
        p_UnmapBuffer(I(c, 0));
    }
    DONE;
}

FN(attachShader) { p_AttachShader(id_of(c, 0, PROGRAM), id_of(c, 1, SHADER)); DONE; }
FN(detachShader) { p_DetachShader(id_of(c, 0, PROGRAM), id_of(c, 1, SHADER)); DONE; }
static void shader_fault(Call *c, GLuint id) {
    GLint type = 0, n = 0;
    char log[600] = "", *source = NULL;
    c->g->bad_shader = 1;
    if (c->g->host->notes++ >= MOST_NOTES) return;
    p_GetShaderiv(id, GL_SHADER_TYPE, &type);
    p_GetShaderInfoLog(id, sizeof log, NULL, log);
    p_GetShaderiv(id, GL_SHADER_SOURCE_LENGTH, &n);
    if (n > 0 && (source = calloc(1, (size_t)n + 1))) p_GetShaderSource(id, n, NULL, source);
    JSContext *ctx = c->ctx;
    JSValue f = JS_GetPropertyStr(ctx, c->g->host->bf, "shaderFault");
    JSValue args[3] = {JS_NewString(ctx, type == GL_VERTEX_SHADER ? "vertex" : "fragment"), JS_NewString(ctx, log), JS_NewString(ctx, source ? source : "")};
    free(source);
    JS_FreeValue(ctx, JS_Call(ctx, f, c->g->host->bf, 3, (JSValueConst *)args));
    for (int i = 0; i < 3; i++) JS_FreeValue(ctx, args[i]);
    JS_FreeValue(ctx, f);
}

FN(compileShader) {
    GLuint id = id_of(c, 0, SHADER);
    GLint ok = 1;
    p_CompileShader(id);
    if (id) p_GetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) shader_fault(c, id);
    DONE;
}
FN(linkProgram) {
    GLuint id = id_of(c, 0, PROGRAM);
    GLint ok = 1;
    p_LinkProgram(id);
    if (id) p_GetProgramiv(id, GL_LINK_STATUS, &ok);
    if (ok || c->g->bad_shader) DONE;
    char log[500] = "", message[600];
    p_GetProgramInfoLog(id, sizeof log, NULL, log);
    snprintf(message, sizeof message, "The shader program does not link: %s", log);
    note(c->g->host, "error", "webgl-shader", message);
    DONE;
}
FN(useProgram) { p_UseProgram(id_of(c, 0, PROGRAM)); DONE; }
FN(validateProgram) { p_ValidateProgram(id_of(c, 0, PROGRAM)); DONE; }
FN(shaderSource) {
    size_t n;
    const char *s = text_of(c, 1, &n);
    if (!s) return JS_EXCEPTION;
    GLint length = (GLint)n;
    GLuint shader = id_of(c, 0, SHADER);
    if (!charge(c->g, SHADER, shader, 0, n)) {
        JS_FreeCString(c->ctx, s);
        return too_heavy(c);
    }
    p_ShaderSource(shader, 1, &s, &length);
    JS_FreeCString(c->ctx, s);
    DONE;
}
FN(bindAttribLocation) {
    const char *s = text_of(c, 2, NULL);
    if (!s) return JS_EXCEPTION;
    p_BindAttribLocation(id_of(c, 0, PROGRAM), I(c, 1), s);
    JS_FreeCString(c->ctx, s);
    DONE;
}
FN(getAttribLocation) {
    const char *s = text_of(c, 1, NULL);
    if (!s) return JS_EXCEPTION;
    GLint at = p_GetAttribLocation(id_of(c, 0, PROGRAM), s);
    JS_FreeCString(c->ctx, s);
    return JS_NewInt32(c->ctx, at);
}
FN(getUniformLocation) {
    const char *s = text_of(c, 1, NULL);
    if (!s) return JS_EXCEPTION;
    GLint at = p_GetUniformLocation(id_of(c, 0, PROGRAM), s);
    JS_FreeCString(c->ctx, s);
    if (at < 0) return JS_NULL;
    JSValue v = JS_NewObjectClass(c->ctx, c->g->host->location_class);
    JS_SetOpaque(v, (void *)(intptr_t)(at + 1));
    return v;
}
FN(getUniformBlockIndex) {
    const char *s = text_of(c, 1, NULL);
    if (!s) return JS_EXCEPTION;
    GLuint at = p_GetUniformBlockIndex(id_of(c, 0, PROGRAM), s);
    JS_FreeCString(c->ctx, s);
    return JS_NewUint32(c->ctx, at);
}
FN(uniformBlockBinding) { p_UniformBlockBinding(id_of(c, 0, PROGRAM), I(c, 1), I(c, 2)); DONE; }

static JSValue flag_or_int(Call *c, GLenum name, GLint value) {
    int flag = name == GL_COMPILE_STATUS || name == GL_LINK_STATUS || name == GL_DELETE_STATUS || name == GL_VALIDATE_STATUS;
    return flag ? JS_NewBool(c->ctx, value != 0) : JS_NewInt32(c->ctx, value);
}
FN(getProgramParameter) { GLint v = 0; p_GetProgramiv(id_of(c, 0, PROGRAM), I(c, 1), &v); return flag_or_int(c, I(c, 1), v); }
FN(getShaderParameter) { GLint v = 0; p_GetShaderiv(id_of(c, 0, SHADER), I(c, 1), &v); return flag_or_int(c, I(c, 1), v); }

#define GET_LOG(js, length_call, text_call, kind, length_name) FN(js) { \
    GLint n = 0; \
    GLuint id = id_of(c, 0, kind); \
    length_call(id, length_name, &n); \
    char *text = calloc(1, (size_t)n + 1); \
    if (!text) return JS_ThrowOutOfMemory(c->ctx); \
    if (n > 0) text_call(id, n, NULL, text); \
    JSValue v = JS_NewString(c->ctx, text); \
    free(text); \
    return v; }
GET_LOG(getProgramInfoLog, p_GetProgramiv, p_GetProgramInfoLog, PROGRAM, GL_INFO_LOG_LENGTH)
GET_LOG(getShaderInfoLog, p_GetShaderiv, p_GetShaderInfoLog, SHADER, GL_INFO_LOG_LENGTH)
GET_LOG(getShaderSource, p_GetShaderiv, p_GetShaderSource, SHADER, GL_SHADER_SOURCE_LENGTH)

#define GET_ACTIVE(js, call) FN(js) { \
    char name[512] = ""; \
    GLint size = 0; \
    GLenum type = 0; \
    call(id_of(c, 0, PROGRAM), I(c, 1), sizeof name, NULL, &size, &type, name); \
    static const char *const keys[] = {"size", "type"}; \
    JSValue o = object(c, keys, (int[]){size, (int)type}, 2); \
    JS_SetPropertyStr(c->ctx, o, "name", JS_NewString(c->ctx, name)); \
    return o; }
GET_ACTIVE(getActiveUniform, p_GetActiveUniform)
GET_ACTIVE(getActiveAttrib, p_GetActiveAttrib)

FN(getShaderPrecisionFormat) {
    GLint range[2] = {0}, precision = 0;
    p_GetShaderPrecisionFormat(I(c, 0), I(c, 1), range, &precision);
    static const char *const keys[] = {"rangeMin", "rangeMax", "precision"};
    return object(c, keys, (int[]){range[0], range[1], precision}, 3);
}

static int location(Call *c, GLint *at) {
    void *p = JS_GetOpaque(arg(c, 0), c->g->host->location_class);
    *at = (GLint)(intptr_t)p - 1;
    return p != NULL;
}

#define U1(js, name, get) FN(js) { GLint at; if (location(c, &at)) p_##name(at, get(c, 1)); DONE; }
#define U2(js, name, get) FN(js) { GLint at; if (location(c, &at)) p_##name(at, get(c, 1), get(c, 2)); DONE; }
#define U3(js, name, get) FN(js) { GLint at; if (location(c, &at)) p_##name(at, get(c, 1), get(c, 2), get(c, 3)); DONE; }
#define U4(js, name, get) FN(js) { GLint at; if (location(c, &at)) p_##name(at, get(c, 1), get(c, 2), get(c, 3), get(c, 4)); DONE; }
U1(uniform1f, Uniform1f, F) U2(uniform2f, Uniform2f, F) U3(uniform3f, Uniform3f, F) U4(uniform4f, Uniform4f, F)
U1(uniform1i, Uniform1i, I) U2(uniform2i, Uniform2i, I) U3(uniform3i, Uniform3i, I) U4(uniform4i, Uniform4i, I)
U1(uniform1ui, Uniform1ui, I) U2(uniform2ui, Uniform2ui, I) U3(uniform3ui, Uniform3ui, I) U4(uniform4ui, Uniform4ui, I)

typedef struct { const void *data; size_t count; void *owned; uint32_t inline_data[64]; } Numbers;

static int numbers(Call *c, int i, int wanted, int offset_arg, Numbers *out) {
    View v;
    out->owned = NULL;
    if (view_of(c->ctx, arg(c, i), &v) && JS_GetTypedArrayType(arg(c, i)) == wanted) {
        if (!slice(c, &v, offset_arg, offset_arg + 1)) return 0;
        out->data = v.data;
        out->count = v.bytes / 4;
        return 1;
    }
    int n = prop_int(c->ctx, arg(c, i), "length");
    if (n < 0 || n > MOST_NUMBERS) return 0;
    uint32_t *to = n <= 64 ? out->inline_data : (out->owned = calloc((size_t)n, 4));
    if (!to) return 0;
    for (int k = 0; k < n; k++) {
        double d = 0;
        JSValue item = JS_GetPropertyUint32(c->ctx, arg(c, i), k);
        JS_ToFloat64(c->ctx, &d, item);
        JS_FreeValue(c->ctx, item);
        if (wanted == JS_TYPED_ARRAY_FLOAT32) {
            float f = (float)d;
            memcpy(to + k, &f, 4);
        } else {
            to[k] = (uint32_t)(int64_t)d;
        }
    }
    out->data = to;
    out->count = (size_t)n;
    make_current(c->g);
    return 1;
}

#define UV(js, name, width, wanted) FN(js) { \
    GLint at; \
    Numbers n; \
    if (!location(c, &at)) DONE; \
    if (!numbers(c, 1, wanted, 2, &n)) return out_of_range(c, #js); \
    p_##name(at, (GLsizei)(n.count / width), n.data); \
    free(n.owned); \
    DONE; }
UV(uniform1fv, Uniform1fv, 1, JS_TYPED_ARRAY_FLOAT32) UV(uniform2fv, Uniform2fv, 2, JS_TYPED_ARRAY_FLOAT32)
UV(uniform3fv, Uniform3fv, 3, JS_TYPED_ARRAY_FLOAT32) UV(uniform4fv, Uniform4fv, 4, JS_TYPED_ARRAY_FLOAT32)
UV(uniform1iv, Uniform1iv, 1, JS_TYPED_ARRAY_INT32) UV(uniform2iv, Uniform2iv, 2, JS_TYPED_ARRAY_INT32)
UV(uniform3iv, Uniform3iv, 3, JS_TYPED_ARRAY_INT32) UV(uniform4iv, Uniform4iv, 4, JS_TYPED_ARRAY_INT32)
UV(uniform1uiv, Uniform1uiv, 1, JS_TYPED_ARRAY_UINT32) UV(uniform2uiv, Uniform2uiv, 2, JS_TYPED_ARRAY_UINT32)
UV(uniform3uiv, Uniform3uiv, 3, JS_TYPED_ARRAY_UINT32) UV(uniform4uiv, Uniform4uiv, 4, JS_TYPED_ARRAY_UINT32)

#define UM(js, name, width) FN(js) { \
    GLint at; \
    Numbers n; \
    if (!location(c, &at)) DONE; \
    if (!numbers(c, 2, JS_TYPED_ARRAY_FLOAT32, 3, &n)) return out_of_range(c, #js); \
    p_##name(at, (GLsizei)(n.count / width), B(c, 1), n.data); \
    free(n.owned); \
    DONE; }
UM(uniformMatrix2fv, UniformMatrix2fv, 4) UM(uniformMatrix3fv, UniformMatrix3fv, 9) UM(uniformMatrix4fv, UniformMatrix4fv, 16)

static JSValue too_short(Call *c, Numbers *n, const char *name) {
    free(n->owned);
    return out_of_range(c, name);
}

#define AV(js, name, width) FN(js) { \
    Numbers n; \
    if (!numbers(c, 1, JS_TYPED_ARRAY_FLOAT32, 99, &n)) return out_of_range(c, #js); \
    if (n.count < width) return too_short(c, &n, #js); \
    p_##name(I(c, 0), n.data); \
    free(n.owned); \
    DONE; }
AV(vertexAttrib1fv, VertexAttrib1fv, 1) AV(vertexAttrib2fv, VertexAttrib2fv, 2)
AV(vertexAttrib3fv, VertexAttrib3fv, 3) AV(vertexAttrib4fv, VertexAttrib4fv, 4)

#define ATTRIBUTE_VALUE(js, count) FN(js) { \
    GLfloat v[4] = {0, 0, 0, 1}; \
    for (int i = 0; i < count; i++) v[i] = F(c, i + 1); \
    p_VertexAttrib4fv(I(c, 0), v); \
    DONE; }
ATTRIBUTE_VALUE(vertexAttrib1f, 1) ATTRIBUTE_VALUE(vertexAttrib2f, 2) ATTRIBUTE_VALUE(vertexAttrib3f, 3) ATTRIBUTE_VALUE(vertexAttrib4f, 4)

#define CLEAR_BUFFER(js, name, wanted) FN(js) { \
    Numbers n; \
    size_t need = I(c, 0) == GL_COLOR ? 4 : 1; \
    if (!numbers(c, 2, wanted, 3, &n)) return out_of_range(c, #js); \
    if (n.count < need) return too_short(c, &n, #js); \
    touch(c->g); \
    p_##name(I(c, 0), I(c, 1), n.data); \
    free(n.owned); \
    DONE; }
CLEAR_BUFFER(clearBufferfv, ClearBufferfv, JS_TYPED_ARRAY_FLOAT32)
CLEAR_BUFFER(clearBufferiv, ClearBufferiv, JS_TYPED_ARRAY_INT32)
CLEAR_BUFFER(clearBufferuiv, ClearBufferuiv, JS_TYPED_ARRAY_UINT32)

static int channels(GLenum format) {
    switch (format) {
        case GL_RED: case GL_RED_INTEGER: case GL_ALPHA: case GL_LUMINANCE: case GL_DEPTH_COMPONENT: return 1;
        case GL_RG: case GL_RG_INTEGER: case GL_LUMINANCE_ALPHA: return 2;
        case GL_RGB: case GL_RGB_INTEGER: case GL_SRGB_EXT: return 3;
        case GL_RGBA: case GL_RGBA_INTEGER: case GL_SRGB_ALPHA_EXT: return 4;
        default: return 0;
    }
}

static int pixel_bytes(GLenum format, GLenum type) {
    switch (type) {
        case GL_UNSIGNED_BYTE: case GL_BYTE: return channels(format);
        case GL_UNSIGNED_SHORT: case GL_SHORT: case GL_HALF_FLOAT: case GL_HALF_FLOAT_OES: return channels(format) * 2;
        case GL_UNSIGNED_INT: case GL_INT: case GL_FLOAT: return channels(format) * 4;
        case GL_UNSIGNED_SHORT_5_6_5: case GL_UNSIGNED_SHORT_4_4_4_4: case GL_UNSIGNED_SHORT_5_5_5_1: return 2;
        case GL_UNSIGNED_INT_2_10_10_10_REV: case GL_UNSIGNED_INT_10F_11F_11F_REV: case GL_UNSIGNED_INT_5_9_9_9_REV: case GL_UNSIGNED_INT_24_8: return 4;
        case GL_FLOAT_32_UNSIGNED_INT_24_8_REV: return 8;
        default: return 0;
    }
}

typedef struct { const void *data; void *owned; int width, height; JSValue keep; } Upload;

static size_t row_bytes(BfGl *g, int width, int bpp) {
    size_t row = (size_t)(g->row_length ? g->row_length : width) * (size_t)bpp;
    size_t a = (size_t)g->alignment;
    return (row + a - 1) / a * a;
}

static JSValue prepare_view(Call *c, int i, int offset_arg, int w, int h, int d, GLenum format, GLenum type, Upload *up) {
    BfGl *g = c->g;
    View v;
    JSValueConst source = arg(c, i);
    memset(up, 0, sizeof *up);
    up->keep = JS_UNDEFINED;
    if (w > LARGEST_UPLOAD_SIDE || h > LARGEST_UPLOAD_SIDE || d > LARGEST_UPLOAD_SIDE) return JS_ThrowRangeError(c->ctx, "WebGL texture upload: %d x %d x %d is too large", w, h, d);
    up->width = w;
    up->height = h;
    if (absent(source)) return JS_UNDEFINED;
    if (JS_IsNumber(source)) {
        if (offset_of(c, i) < 0) return negative(c, "texture upload");
        if (!bound(GL_PIXEL_UNPACK_BUFFER_BINDING)) return JS_ThrowTypeError(c->ctx, "WebGL texture upload: no PIXEL_UNPACK_BUFFER is bound");
        up->data = (void *)(intptr_t)offset_of(c, i);
        return JS_UNDEFINED;
    }
    if (!view_of(c->ctx, source, &v)) return JS_ThrowTypeError(c->ctx, "WebGL texture upload: unsupported source");
    if (bound(GL_PIXEL_UNPACK_BUFFER_BINDING)) return JS_ThrowTypeError(c->ctx, "WebGL texture upload: a PIXEL_UNPACK_BUFFER is bound");
    if (!slice(c, &v, offset_arg, -1)) return out_of_range(c, "texture upload");
    int bpp = pixel_bytes(format, type);
    if (!bpp) return JS_ThrowTypeError(c->ctx, "WebGL texture upload: format 0x%x type 0x%x is not implemented", format, type);
    if (w <= 0 || h <= 0 || d <= 0) return JS_UNDEFINED;
    size_t row = row_bytes(g, w, bpp);
    size_t rows = (size_t)(g->skip_images + d - 1) * (size_t)(g->image_height ? g->image_height : h) + (size_t)g->skip_rows + (size_t)h - 1;
    size_t need = rows * row + (size_t)(g->skip_pixels + w) * (size_t)bpp;
    if (need > v.bytes) return out_of_range(c, "texture upload");
    up->data = v.data;
    int premultiply = g->premultiply && (format == GL_RGBA || format == GL_SRGB_ALPHA_EXT);
    if (!g->flip_y && !premultiply) return JS_UNDEFINED;
    if (d > 1) return JS_ThrowTypeError(c->ctx, "WebGL texImage3D: flipY and premultiplyAlpha are not allowed");
    if (premultiply && type != GL_UNSIGNED_BYTE) return JS_ThrowTypeError(c->ctx, "WebGL premultiplyAlpha for type 0x%x is not implemented", type);
    uint8_t *copy = calloc(1, v.bytes);
    if (!copy) return JS_ThrowOutOfMemory(c->ctx);
    size_t start = (size_t)g->skip_rows * row, tight = (size_t)(g->skip_pixels + w) * (size_t)bpp;
    for (int y = 0; y < h; y++) {
        const uint8_t *from = v.data + start + (size_t)(g->flip_y ? h - 1 - y : y) * row;
        uint8_t *to = copy + start + (size_t)y * row;
        memcpy(to, from, tight);
        if (premultiply) for (size_t x = 0; x + 3 < tight; x += 4)
            for (int k = 0; k < 3; k++) to[x + k] = (uint8_t)((to[x + k] * to[x + 3] + 127) / 255);
    }
    up->owned = copy;
    up->data = copy;
    return JS_UNDEFINED;
}

static uint16_t half_of(uint8_t v) {
    if (!v) return 0;
    float f = v / 255.0f;
    uint32_t bits;
    memcpy(&bits, &f, 4);
    return (uint16_t)(((bits >> 23) - 112) << 10 | (bits >> 13 & 0x3ff));
}

static int pick_channels(GLenum format, const uint8_t *rgba, uint8_t *out) {
    int n = channels(format);
    memcpy(out, rgba, 4);
    if (format == GL_ALPHA) out[0] = rgba[3];
    if (format == GL_LUMINANCE_ALPHA) out[1] = rgba[3];
    return n;
}

static void put_texel(uint8_t *to, const uint8_t *v, int n, GLenum type) {
    uint16_t packed = 0;
    switch (type) {
        case GL_FLOAT:
            for (int k = 0; k < n; k++) memcpy(to + k * 4, &(float){v[k] / 255.0f}, 4);
            return;
        case GL_HALF_FLOAT: case GL_HALF_FLOAT_OES:
            for (int k = 0; k < n; k++) memcpy(to + k * 2, &(uint16_t){half_of(v[k])}, 2);
            return;
        case GL_UNSIGNED_SHORT_5_6_5: packed = (uint16_t)((v[0] >> 3) << 11 | (v[1] >> 2) << 5 | v[2] >> 3); break;
        case GL_UNSIGNED_SHORT_4_4_4_4: packed = (uint16_t)((v[0] >> 4) << 12 | (v[1] >> 4) << 8 | (v[2] >> 4) << 4 | v[3] >> 4); break;
        case GL_UNSIGNED_SHORT_5_5_5_1: packed = (uint16_t)((v[0] >> 3) << 11 | (v[1] >> 3) << 6 | (v[2] >> 3) << 1 | v[3] >> 7); break;
        default:
            memcpy(to, v, (size_t)n);
            return;
    }
    memcpy(to, &packed, 2);
}

static int takes_images(GLenum format, GLenum type) {
    int n = channels(format);
    switch (type) {
        case GL_UNSIGNED_BYTE: case GL_FLOAT: case GL_HALF_FLOAT: case GL_HALF_FLOAT_OES: return n && format != GL_DEPTH_COMPONENT;
        case GL_UNSIGNED_SHORT_5_6_5: return format == GL_RGB;
        case GL_UNSIGNED_SHORT_4_4_4_4: case GL_UNSIGNED_SHORT_5_5_5_1: return format == GL_RGBA;
        default: return 0;
    }
}

static JSValue prepare_source(Call *c, int i, GLenum format, GLenum type, Upload *up) {
    BfGl *g = c->g;
    JSContext *ctx = c->ctx;
    View v;
    memset(up, 0, sizeof *up);
    up->keep = JS_UNDEFINED;
    if (!JS_IsObject(arg(c, i))) return JS_ThrowTypeError(ctx, "WebGL texture upload: missing image");
    JSValueConst source = arg(c, i);
    JSValue f = JS_GetPropertyStr(ctx, g->host->bf, "pixelsOf");
    JSValue image = JS_Call(ctx, f, g->host->bf, 1, &source);
    JS_FreeValue(ctx, f);
    if (JS_IsException(image)) return image;
    up->width = prop_int(ctx, image, "width");
    up->height = prop_int(ctx, image, "height");
    int raw = prop_int(ctx, image, "raw");
    up->keep = JS_GetPropertyStr(ctx, image, "data");
    JS_FreeValue(ctx, image);
    make_current(g);
    if (bound(GL_PIXEL_UNPACK_BUFFER_BINDING)) {
        JS_FreeValue(ctx, up->keep);
        return JS_ThrowTypeError(ctx, "WebGL texture upload: a PIXEL_UNPACK_BUFFER is bound");
    }
    int ok = view_of(ctx, up->keep, &v) && up->width > 0 && up->height > 0 && up->width <= LARGEST_UPLOAD_SIDE && up->height <= LARGEST_UPLOAD_SIDE;
    size_t pixels = ok ? (size_t)up->width * (size_t)up->height : 0;
    if (!ok || v.bytes < pixels * 4) {
        JS_FreeValue(ctx, up->keep);
        return JS_ThrowTypeError(ctx, "WebGL texture upload: image has no RGBA pixels");
    }
    int flip_y = g->flip_y && !raw, premultiply = g->premultiply && !raw;
    size_t each = (size_t)pixel_bytes(format, type);
    if (!takes_images(format, type)) {
        JS_FreeValue(ctx, up->keep);
        return JS_ThrowTypeError(ctx, "WebGL image upload: format 0x%x type 0x%x is not implemented", format, type);
    }
    if (type == GL_UNSIGNED_BYTE && each == 4 && !flip_y && !premultiply) {
        up->data = v.data;
        return JS_UNDEFINED;
    }
    uint8_t *copy = malloc(pixels * each);
    if (!copy) {
        JS_FreeValue(ctx, up->keep);
        return JS_ThrowOutOfMemory(ctx);
    }
    uint8_t *to = copy;
    for (int y = 0; y < up->height; y++) {
        const uint8_t *from = v.data + (size_t)(flip_y ? up->height - 1 - y : y) * (size_t)up->width * 4;
        for (int x = 0; x < up->width; x++, from += 4, to += each) {
            uint8_t rgba[4], picked[4];
            for (int k = 0; k < 4; k++) rgba[k] = k < 3 && premultiply ? (uint8_t)((from[k] * from[3] + 127) / 255) : from[k];
            put_texel(to, picked, pick_channels(format, rgba, picked), type);
        }
    }
    up->owned = copy;
    up->data = copy;
    return JS_UNDEFINED;
}

static int in_first_version(GLenum name) { return name == GL_UNPACK_ALIGNMENT || name == GL_PACK_ALIGNMENT || (name >= UNPACK_FLIP_Y_WEBGL && name <= UNPACK_COLORSPACE_CONVERSION_WEBGL); }

static void tight_unpack(BfGl *g, int on) {
    p_PixelStorei(GL_UNPACK_ALIGNMENT, on ? 1 : g->alignment);
    if (g->first) return;
    p_PixelStorei(GL_UNPACK_ROW_LENGTH, on ? 0 : g->row_length);
    p_PixelStorei(GL_UNPACK_SKIP_ROWS, on ? 0 : g->skip_rows);
    p_PixelStorei(GL_UNPACK_SKIP_PIXELS, on ? 0 : g->skip_pixels);
}

static void drop_upload(Call *c, Upload *up) {
    free(up->owned);
    JS_FreeValue(c->ctx, up->keep);
}

static JSValue uploaded(Call *c, Upload *up) {
    if (c->g->drawn) p_Flush();
    drop_upload(c, up);
    return JS_UNDEFINED;
}

static uint64_t upload_bytes(GLenum internal, GLenum format, GLenum type) {
    uint64_t sent = (uint64_t)pixel_bytes(format, type), kept = texel_bytes(internal);
    return internal == format && sent > kept ? sent : kept;
}

static GLenum drawable_format(BfGl *g, GLenum internal, GLenum type) {
    if (type != GL_FLOAT) return internal;
    if (internal == GL_RGBA && g->sizes_rgba) return GL_RGBA32F;
    return internal == GL_RGB && g->sizes_rgb ? GL_RGB32F : internal;
}

FN(texImage2D) {
    Upload up;
    JSValue r;
    if (c->argc < 9) {
        r = prepare_source(c, 5, I(c, 3), I(c, 4), &up);
        if (JS_IsException(r)) return r;
        if (!charge_level(c, I(c, 0), I(c, 1), volume(up.width, up.height, 1) * upload_bytes(I(c, 2), I(c, 3), I(c, 4)))) {
            drop_upload(c, &up);
            return too_heavy(c);
        }
        tight_unpack(c->g, 1);
        p_TexImage2D(I(c, 0), I(c, 1), drawable_format(c->g, I(c, 2), I(c, 4)), up.width, up.height, 0, I(c, 3), I(c, 4), up.data);
        tight_unpack(c->g, 0);
    } else {
        r = prepare_view(c, 8, 9, I(c, 3), I(c, 4), 1, I(c, 6), I(c, 7), &up);
        if (JS_IsException(r)) return r;
        if (!charge_level(c, I(c, 0), I(c, 1), volume(up.width, up.height, 1) * upload_bytes(I(c, 2), I(c, 6), I(c, 7)))) {
            drop_upload(c, &up);
            return too_heavy(c);
        }
        p_TexImage2D(I(c, 0), I(c, 1), drawable_format(c->g, I(c, 2), I(c, 7)), up.width, up.height, I(c, 5), I(c, 6), I(c, 7), up.data);
    }
    return uploaded(c, &up);
}
FN(texSubImage2D) {
    Upload up;
    JSValue r;
    int sized = c->argc >= 9;
    GLenum format = I(c, sized ? 6 : 4), type = I(c, sized ? 7 : 5);
    View probe;
    int image = !sized || (JS_IsObject(arg(c, 8)) && !view_of(c->ctx, arg(c, 8), &probe));
    if (image) {
        r = prepare_source(c, sized ? 8 : 6, format, type, &up);
        if (JS_IsException(r)) return r;
        if (sized && (I(c, 4) != up.width || I(c, 5) != up.height)) {
            drop_upload(c, &up);
            return JS_ThrowTypeError(c->ctx, "WebGL texSubImage2D: a partial image upload is not implemented");
        }
        tight_unpack(c->g, 1);
        p_TexSubImage2D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), up.width, up.height, format, type, up.data);
        tight_unpack(c->g, 0);
    } else {
        r = prepare_view(c, 8, 9, I(c, 4), I(c, 5), 1, format, type, &up);
        if (JS_IsException(r)) return r;
        p_TexSubImage2D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), up.width, up.height, format, type, up.data);
    }
    return uploaded(c, &up);
}
FN(texImage3D) {
    Upload up;
    JSValue r = prepare_view(c, 9, 10, I(c, 3), I(c, 4), I(c, 5), I(c, 7), I(c, 8), &up);
    if (JS_IsException(r)) return r;
    if (!charge_level(c, I(c, 0), I(c, 1), volume(up.width, up.height, I(c, 5)) * texel_bytes(I(c, 2)))) {
        drop_upload(c, &up);
        return too_heavy(c);
    }
    p_TexImage3D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4), I(c, 5), I(c, 6), I(c, 7), I(c, 8), up.data);
    return uploaded(c, &up);
}
FN(texSubImage3D) {
    Upload up;
    JSValue r = prepare_view(c, 10, 11, I(c, 5), I(c, 6), I(c, 7), I(c, 8), I(c, 9), &up);
    if (JS_IsException(r)) return r;
    p_TexSubImage3D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4), I(c, 5), I(c, 6), I(c, 7), I(c, 8), I(c, 9), up.data);
    return uploaded(c, &up);
}
static JSValue compressed_view(Call *c, int i, View *v) {
    if (!view_of(c->ctx, arg(c, i), v)) return JS_ThrowTypeError(c->ctx, "WebGL compressed upload needs an array");
    return slice(c, v, i + 1, i + 2) ? JS_UNDEFINED : out_of_range(c, "compressed upload");
}
FN(compressedTexImage2D) {
    View v;
    JSValue r = compressed_view(c, 6, &v);
    if (JS_IsException(r)) return r;
    if (!charge_level(c, I(c, 0), I(c, 1), v.bytes)) return too_heavy(c);
    p_CompressedTexImage2D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4), I(c, 5), (GLsizei)v.bytes, v.data);
    DONE;
}
FN(compressedTexSubImage2D) {
    View v;
    JSValue r = compressed_view(c, 7, &v);
    if (JS_IsException(r)) return r;
    p_CompressedTexSubImage2D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4), I(c, 5), I(c, 6), (GLsizei)v.bytes, v.data);
    DONE;
}
FN(compressedTexImage3D) {
    View v;
    JSValue r = compressed_view(c, 7, &v);
    if (JS_IsException(r)) return r;
    if (!charge_level(c, I(c, 0), I(c, 1), v.bytes)) return too_heavy(c);
    p_CompressedTexImage3D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4), I(c, 5), I(c, 6), (GLsizei)v.bytes, v.data);
    DONE;
}
FN(compressedTexSubImage3D) {
    View v;
    JSValue r = compressed_view(c, 9, &v);
    if (JS_IsException(r)) return r;
    p_CompressedTexSubImage3D(I(c, 0), I(c, 1), I(c, 2), I(c, 3), I(c, 4), I(c, 5), I(c, 6), I(c, 7), I(c, 8), (GLsizei)v.bytes, v.data);
    DONE;
}

static int *own_store(BfGl *g, GLenum name) {
    switch (name) {
        case UNPACK_FLIP_Y_WEBGL: return &g->flip_y;
        case UNPACK_PREMULTIPLY_ALPHA_WEBGL: return &g->premultiply;
        case UNPACK_COLORSPACE_CONVERSION_WEBGL: return &g->colorspace;
        case GL_UNPACK_ALIGNMENT: return &g->alignment;
        case GL_UNPACK_ROW_LENGTH: return &g->row_length;
        case GL_UNPACK_SKIP_ROWS: return &g->skip_rows;
        case GL_UNPACK_SKIP_PIXELS: return &g->skip_pixels;
        case GL_UNPACK_IMAGE_HEIGHT: return &g->image_height;
        case GL_UNPACK_SKIP_IMAGES: return &g->skip_images;
        case GL_PACK_ALIGNMENT: return &g->pack_alignment;
        case GL_PACK_ROW_LENGTH: return &g->pack_row_length;
        case GL_PACK_SKIP_ROWS: return &g->pack_skip_rows;
        case GL_PACK_SKIP_PIXELS: return &g->pack_skip_pixels;
        default: return NULL;
    }
}
static int store_is_good(GLenum name, int v) {
    if (name == GL_UNPACK_ALIGNMENT || name == GL_PACK_ALIGNMENT) return v == 1 || v == 2 || v == 4 || v == 8;
    return v >= 0 && (name >= UNPACK_FLIP_Y_WEBGL || v <= LARGEST_UPLOAD_SIDE);
}
FN(pixelStorei) {
    GLenum name = I(c, 0);
    int *own = own_store(c->g, name);
    if (c->g->first && !in_first_version(name)) own = NULL;
    if (own && !store_is_good(name, I(c, 1))) return JS_ThrowRangeError(c->ctx, "WebGL pixelStorei: %d is not possible here", I(c, 1));
    if (own) *own = I(c, 1);
    if (name < UNPACK_FLIP_Y_WEBGL || name > UNPACK_COLORSPACE_CONVERSION_WEBGL) p_PixelStorei(name, I(c, 1));
    DONE;
}

FN(readPixels) {
    View v = {0};
    void *to;
    int w = I(c, 2), h = I(c, 3), bpp = pixel_bytes(I(c, 4), I(c, 5));
    if (JS_IsNumber(arg(c, 6))) {
        if (offset_of(c, 6) < 0) return negative(c, "readPixels");
        if (!bound(GL_PIXEL_PACK_BUFFER_BINDING)) return JS_ThrowTypeError(c->ctx, "WebGL readPixels: no PIXEL_PACK_BUFFER is bound");
        to = (void *)(intptr_t)offset_of(c, 6);
    } else {
        BfGl *g = c->g;
        if (bound(GL_PIXEL_PACK_BUFFER_BINDING)) return JS_ThrowTypeError(c->ctx, "WebGL readPixels: a PIXEL_PACK_BUFFER is bound");
        if (!view_of(c->ctx, arg(c, 6), &v)) return JS_ThrowTypeError(c->ctx, "WebGL readPixels needs an array");
        if (!slice(c, &v, 7, -1) || !bpp || w < 0 || h < 0 || w > LARGEST_UPLOAD_SIDE || h > LARGEST_UPLOAD_SIDE) return out_of_range(c, "readPixels");
        if (!w || !h) DONE;
        size_t row = (size_t)(g->pack_row_length ? g->pack_row_length : w) * (size_t)bpp, step = (size_t)g->pack_alignment;
        row = (row + step - 1) / step * step;
        if ((size_t)(g->pack_skip_rows + h) * row + (size_t)(g->pack_skip_pixels + w) * (size_t)bpp > v.bytes + row) return out_of_range(c, "readPixels");
        to = (void *)v.data;
    }
    int swapped = begin_default_read(c->g);
    p_ReadPixels(I(c, 0), I(c, 1), w, h, I(c, 4), I(c, 5), to);
    if (swapped) rebind(c->g);
    DONE;
}

static const char *error_name(GLenum error) {
    switch (error) {
        case GL_INVALID_ENUM: return "INVALID_ENUM";
        case GL_INVALID_VALUE: return "INVALID_VALUE";
        case GL_INVALID_OPERATION: return "INVALID_OPERATION";
        case GL_INVALID_FRAMEBUFFER_OPERATION: return "INVALID_FRAMEBUFFER_OPERATION";
        case GL_OUT_OF_MEMORY: return "OUT_OF_MEMORY";
        default: return "CONTEXT_LOST";
    }
}

static void GL_APIENTRY keep_message(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar *text, const void *user) {
    BfGl *g = (BfGl *)user;
    (void)source; (void)id; (void)severity; (void)length;
    if (type == GL_DEBUG_TYPE_ERROR_ANGLE) snprintf(g->message, sizeof g->message, "%s", text);
}

static GLenum check_error(BfGl *g, const char *method) {
    GLenum error = p_GetError();
    if (error == GL_NO_ERROR) return error;
    char text[600];
    int serious = error == GL_OUT_OF_MEMORY || error == GL_CONTEXT_LOST_ANGLE;
    if (!g->error) g->error = error;
    for (int i = 0; i < 8 && p_GetError() != GL_NO_ERROR; i++) {}
    snprintf(text, sizeof text, "WebGL %s: %s%s%s", method, error_name(error), g->message[0] ? ". " : "", g->message);
    g->message[0] = 0;
    if (error == GL_CONTEXT_LOST_ANGLE) g->host->lost = 1;
    note(g->host, serious ? "error" : "warning", "webgl-error", text);
    return error;
}

FN(getError) {
    GLenum error = c->g->error;
    c->g->error = GL_NO_ERROR;
    return JS_NewInt32(c->ctx, error);
}
FN(isContextLost) { return JS_FALSE; }
FN(getContextAttributes) {
    BfGl *g = c->g;
    JSValue o = JS_NewObject(c->ctx);
#define ATTRIBUTE(key, value) JS_SetPropertyStr(c->ctx, o, key, JS_NewBool(c->ctx, value));
    ATTRIBUTE("alpha", g->alpha) ATTRIBUTE("depth", g->depth) ATTRIBUTE("stencil", g->stencil) ATTRIBUTE("antialias", g->samples > 0)
    ATTRIBUTE("premultipliedAlpha", g->premultiplied) ATTRIBUTE("preserveDrawingBuffer", g->preserve)
    return o;
}

#include "queries.inc"

enum { FIRST = 1, SECOND = 2, BOTH = 3 };
typedef struct {
    const char *name;
    int versions;
    const char *gl[3], *also[2];
    struct { const char *name; int value; } constants[17];
    struct { const char *name, *method; } methods[4];
} Extension;
static const Extension EXTENSIONS[] = {
    {"ANGLE_instanced_arrays", FIRST, {"GL_ANGLE_instanced_arrays"}, {0}, {{"VERTEX_ATTRIB_ARRAY_DIVISOR_ANGLE", 0x88FE}},
        {{"drawArraysInstancedANGLE", "drawArraysInstanced"}, {"drawElementsInstancedANGLE", "drawElementsInstanced"}, {"vertexAttribDivisorANGLE", "vertexAttribDivisor"}}},
    {"EXT_blend_minmax", FIRST, {"GL_EXT_blend_minmax"}, {0}, {{"MIN_EXT", 0x8007}, {"MAX_EXT", 0x8008}}},
    {"EXT_color_buffer_float", SECOND, {"GL_EXT_color_buffer_float"}},
    {"EXT_color_buffer_half_float", BOTH, {"GL_EXT_color_buffer_half_float"}, {0}, {{"RGBA16F_EXT", 0x881A}, {"RGB16F_EXT", 0x881B}, {"FRAMEBUFFER_ATTACHMENT_COMPONENT_TYPE_EXT", 0x8211}, {"UNSIGNED_NORMALIZED_EXT", 0x8C17}}},
    {"EXT_float_blend", BOTH, {"GL_EXT_float_blend"}},
    {"EXT_frag_depth", FIRST, {"GL_EXT_frag_depth"}},
    {"EXT_shader_texture_lod", FIRST, {"GL_EXT_shader_texture_lod"}},
    {"EXT_sRGB", FIRST, {"GL_EXT_sRGB"}, {0}, {{"SRGB_EXT", 0x8C40}, {"SRGB_ALPHA_EXT", 0x8C42}, {"SRGB8_ALPHA8_EXT", 0x8C43}, {"FRAMEBUFFER_ATTACHMENT_COLOR_ENCODING_EXT", 0x8210}}},
    {"EXT_texture_filter_anisotropic", BOTH, {"GL_EXT_texture_filter_anisotropic"}, {0}, {{"TEXTURE_MAX_ANISOTROPY_EXT", 0x84FE}, {"MAX_TEXTURE_MAX_ANISOTROPY_EXT", 0x84FF}}},
    {"OES_element_index_uint", FIRST, {"GL_OES_element_index_uint"}},
    {"OES_fbo_render_mipmap", FIRST, {"GL_OES_fbo_render_mipmap"}},
    {"OES_standard_derivatives", FIRST, {"GL_OES_standard_derivatives"}, {0}, {{"FRAGMENT_SHADER_DERIVATIVE_HINT_OES", 0x8B8B}}},
    {"OES_texture_float", FIRST, {"GL_OES_texture_float"}, {"GL_CHROMIUM_color_buffer_float_rgba", "GL_CHROMIUM_color_buffer_float_rgb"}},
    {"OES_texture_float_linear", BOTH, {"GL_OES_texture_float_linear"}},
    {"OES_texture_half_float", FIRST, {"GL_OES_texture_half_float"}, {"GL_EXT_color_buffer_half_float"}, {{"HALF_FLOAT_OES", 0x8D61}}},
    {"OES_texture_half_float_linear", FIRST, {"GL_OES_texture_half_float_linear"}},
    {"OES_vertex_array_object", FIRST, {"GL_OES_vertex_array_object"}, {0}, {{"VERTEX_ARRAY_BINDING_OES", 0x85B5}},
        {{"createVertexArrayOES", "createVertexArray"}, {"deleteVertexArrayOES", "deleteVertexArray"}, {"isVertexArrayOES", "isVertexArray"}, {"bindVertexArrayOES", "bindVertexArray"}}},
    {"WEBGL_color_buffer_float", FIRST, {"GL_CHROMIUM_color_buffer_float_rgba"}, {"GL_CHROMIUM_color_buffer_float_rgb"}, {{"RGBA32F_EXT", 0x8814}, {"FRAMEBUFFER_ATTACHMENT_COMPONENT_TYPE_EXT", 0x8211}, {"UNSIGNED_NORMALIZED_EXT", 0x8C17}}},
    {"WEBGL_compressed_texture_s3tc", BOTH, {"GL_EXT_texture_compression_dxt1", "GL_ANGLE_texture_compression_dxt3", "GL_ANGLE_texture_compression_dxt5"}, {0},
        {{"COMPRESSED_RGB_S3TC_DXT1_EXT", 0x83F0}, {"COMPRESSED_RGBA_S3TC_DXT1_EXT", 0x83F1}, {"COMPRESSED_RGBA_S3TC_DXT3_EXT", 0x83F2}, {"COMPRESSED_RGBA_S3TC_DXT5_EXT", 0x83F3}}},
    {"WEBGL_compressed_texture_s3tc_srgb", BOTH, {"GL_EXT_texture_compression_s3tc_srgb"}, {0},
        {{"COMPRESSED_SRGB_S3TC_DXT1_EXT", 0x8C4C}, {"COMPRESSED_SRGB_ALPHA_S3TC_DXT1_EXT", 0x8C4D}, {"COMPRESSED_SRGB_ALPHA_S3TC_DXT3_EXT", 0x8C4E}, {"COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT", 0x8C4F}}},
    {"EXT_texture_compression_bptc", BOTH, {"GL_EXT_texture_compression_bptc"}, {0},
        {{"COMPRESSED_RGBA_BPTC_UNORM_EXT", 0x8E8C}, {"COMPRESSED_SRGB_ALPHA_BPTC_UNORM_EXT", 0x8E8D}, {"COMPRESSED_RGB_BPTC_SIGNED_FLOAT_EXT", 0x8E8E}, {"COMPRESSED_RGB_BPTC_UNSIGNED_FLOAT_EXT", 0x8E8F}}},
    {"EXT_texture_compression_rgtc", BOTH, {"GL_EXT_texture_compression_rgtc"}, {0},
        {{"COMPRESSED_RED_RGTC1_EXT", 0x8DBB}, {"COMPRESSED_SIGNED_RED_RGTC1_EXT", 0x8DBC}, {"COMPRESSED_RED_GREEN_RGTC2_EXT", 0x8DBD}, {"COMPRESSED_SIGNED_RED_GREEN_RGTC2_EXT", 0x8DBE}}},
    {"WEBGL_debug_renderer_info", BOTH, {0}, {0}, {{"UNMASKED_VENDOR_WEBGL", UNMASKED_VENDOR_WEBGL}, {"UNMASKED_RENDERER_WEBGL", UNMASKED_RENDERER_WEBGL}}},
    {"WEBGL_depth_texture", FIRST, {"GL_ANGLE_depth_texture"}, {0}, {{"UNSIGNED_INT_24_8_WEBGL", 0x84FA}}},
    {"WEBGL_draw_buffers", FIRST, {"GL_EXT_draw_buffers"}, {0},
        {{"COLOR_ATTACHMENT0_WEBGL", 0x8CE0}, {"COLOR_ATTACHMENT1_WEBGL", 0x8CE1}, {"COLOR_ATTACHMENT2_WEBGL", 0x8CE2}, {"COLOR_ATTACHMENT3_WEBGL", 0x8CE3}, {"COLOR_ATTACHMENT4_WEBGL", 0x8CE4}, {"COLOR_ATTACHMENT5_WEBGL", 0x8CE5}, {"COLOR_ATTACHMENT6_WEBGL", 0x8CE6}, {"COLOR_ATTACHMENT7_WEBGL", 0x8CE7},
         {"DRAW_BUFFER0_WEBGL", 0x8825}, {"DRAW_BUFFER1_WEBGL", 0x8826}, {"DRAW_BUFFER2_WEBGL", 0x8827}, {"DRAW_BUFFER3_WEBGL", 0x8828}, {"MAX_COLOR_ATTACHMENTS_WEBGL", 0x8CDF}, {"MAX_DRAW_BUFFERS_WEBGL", 0x8824}},
        {{"drawBuffersWEBGL", "drawBuffers"}}},
};
enum { EXTENSION_COUNT = sizeof EXTENSIONS / sizeof *EXTENSIONS };
_Static_assert(EXTENSION_COUNT <= EXTENSION_ROOM, "BfGl has too little room for its extensions");
static const char *const FIRST_NEEDS[] = {"GL_ANGLE_framebuffer_blit", "GL_ANGLE_framebuffer_multisample", "GL_OES_rgb8_rgba8", "GL_OES_packed_depth_stencil", "GL_NV_pixel_buffer_object", "GL_EXT_map_buffer_range", "GL_OES_mapbuffer"};
enum { FIRST_NEED_COUNT = sizeof FIRST_NEEDS / sizeof *FIRST_NEEDS };

static int listed(const char *list, const char *name) {
    size_t n = strlen(name);
    for (const char *p = list; p && (p = strstr(p, name)); p += n)
        if ((p == list || p[-1] == ' ') && (p[n] == ' ' || !p[n])) return 1;
    return 0;
}
static int gl_ready(const char *name, int request) {
    if (listed((const char *)p_GetString(GL_EXTENSIONS), name)) return 1;
    if (!listed((const char *)p_GetString(GL_REQUESTABLE_EXTENSIONS_ANGLE), name)) return 0;
    if (request) p_RequestExtension(name);
    return 1;
}
static int extension_ready(BfGl *g, const Extension *e, int request) {
    if (!(e->versions & (g->first ? FIRST : SECOND))) return 0;
    for (int i = 0; i < 3 && e->gl[i]; i++) if (!gl_ready(e->gl[i], request)) return 0;
    for (int i = 0; request && i < 2 && e->also[i]; i++) gl_ready(e->also[i], 1);
    return 1;
}
static JSValue extension_object(Call *c, const Extension *e);

FN(getExtension) {
    const char *name = text_of(c, 0, NULL);
    JSValue out = JS_NULL;
    if (!name) return JS_EXCEPTION;
    for (int i = 0; i < EXTENSION_COUNT; i++) {
        JSValue *kept = &c->g->extensions[i];
        if (compare_names(EXTENSIONS[i].name, name) || !extension_ready(c->g, &EXTENSIONS[i], 1)) continue;
        if (JS_IsUndefined(*kept)) *kept = extension_object(c, &EXTENSIONS[i]);
        out = JS_DupValue(c->ctx, *kept);
    }
    JS_FreeCString(c->ctx, name);
    c->g->sizes_rgba = listed((const char *)p_GetString(GL_EXTENSIONS), "GL_CHROMIUM_color_buffer_float_rgba");
    c->g->sizes_rgb = listed((const char *)p_GetString(GL_EXTENSIONS), "GL_CHROMIUM_color_buffer_float_rgb");
    return out;
}
FN(getSupportedExtensions) {
    JSValue list = JS_NewArray(c->ctx);
    uint32_t n = 0;
    for (int i = 0; i < EXTENSION_COUNT; i++)
        if (extension_ready(c->g, &EXTENSIONS[i], 0)) JS_SetPropertyUint32(c->ctx, list, n++, JS_NewString(c->ctx, EXTENSIONS[i].name));
    return list;
}

static int build_default(BfGl *g) {
    GLuint rb = 0;
    GLint renderbuffer = 0;
    p_GetIntegerv(GL_RENDERBUFFER_BINDING, &renderbuffer);
    if (!g->draw_fbo) {
        p_GenFramebuffers(1, &g->draw_fbo);
        p_GenRenderbuffers(1, &g->color_rb);
        p_GenRenderbuffers(1, &g->depth_rb);
        p_GenFramebuffers(1, &g->resolve_fbo);
        p_GenRenderbuffers(1, &g->resolve_rb);
    }
    GLenum color = g->alpha ? GL_RGBA8 : GL_RGB8;
    p_BindRenderbuffer(GL_RENDERBUFFER, g->color_rb);
    FOR(g, RenderbufferStorageMultisample)(GL_RENDERBUFFER, g->samples, color, g->width, g->height);
    p_BindFramebuffer(GL_FRAMEBUFFER, g->draw_fbo);
    p_FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, g->color_rb);
    if (g->depth || g->stencil) {
        p_BindRenderbuffer(GL_RENDERBUFFER, g->depth_rb);
        GLenum format = !g->stencil ? GL_DEPTH_COMPONENT24 : g->depth ? GL_DEPTH24_STENCIL8 : GL_STENCIL_INDEX8;
        GLenum place = !g->stencil ? GL_DEPTH_ATTACHMENT : g->depth ? GL_DEPTH_STENCIL_ATTACHMENT : GL_STENCIL_ATTACHMENT;
        FOR(g, RenderbufferStorageMultisample)(GL_RENDERBUFFER, g->samples, format, g->width, g->height);
        p_FramebufferRenderbuffer(GL_FRAMEBUFFER, place, GL_RENDERBUFFER, g->depth_rb);
    }
    GLenum status = p_CheckFramebufferStatus(GL_FRAMEBUFFER);
    p_BindRenderbuffer(GL_RENDERBUFFER, g->resolve_rb);
    p_RenderbufferStorage(GL_RENDERBUFFER, color, g->width, g->height);
    p_BindFramebuffer(GL_FRAMEBUFFER, g->resolve_fbo);
    p_FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, g->resolve_rb);
    if (status == GL_FRAMEBUFFER_COMPLETE) status = p_CheckFramebufferStatus(GL_FRAMEBUFFER);
    p_BindRenderbuffer(GL_RENDERBUFFER, (GLuint)renderbuffer ? (GLuint)renderbuffer : rb);
    rebind(g);
    return status == GL_FRAMEBUFFER_COMPLETE;
}

static void drop_frame(Frame *f) { if (f) f->refs--; }

static int size_is_good(int w, int h) { return w <= LARGEST_SIDE && h <= LARGEST_SIDE && (int64_t)w * h <= MOST_PIXELS; }

static JSValue size_fault(JSContext *ctx, int w, int h) { return JS_ThrowRangeError(ctx, "a WebGL canvas of %d x %d is too large. The limit is %d per side and %d pixels", w, h, LARGEST_SIDE, MOST_PIXELS); }

static int charge_canvas(BfGl *g) {
    uint64_t each = 4 + (g->depth || g->stencil ? 4 : 0);
    return charge(g, RENDERBUFFER, 0, 0, (uint64_t)g->width * (uint64_t)g->height * (each * (g->samples ? g->samples : 1) + 4));
}

FN(bfResize) {
    BfGl *g = c->g;
    int w = I(c, 0) > 0 ? I(c, 0) : 1, h = I(c, 1) > 0 ? I(c, 1) : 1;
    if (!size_is_good(w, h)) return size_fault(c->ctx, w, h);
    g->touched = 1;
    g->presented = 0;
    if (w == g->width && h == g->height) {
        wipe(g);
        DONE;
    }
    g->width = w;
    g->height = h;
    if (!charge_canvas(g)) return too_heavy(c);
    if (!build_default(g)) return JS_ThrowPlainError(c->ctx, "a WebGL canvas of %d x %d is not possible", w, h);
    DONE;
}

static void pack_from(int row_length, int skip_rows, int skip_pixels) {
    p_PixelStorei(GL_PACK_ROW_LENGTH, row_length);
    p_PixelStorei(GL_PACK_SKIP_ROWS, skip_rows);
    p_PixelStorei(GL_PACK_SKIP_PIXELS, skip_pixels);
}

static void read_default(BfGl *g, GLuint buffer, void *to) {
    GLint pack = bound(GL_PIXEL_PACK_BUFFER_BINDING);
    p_BindBuffer(GL_PIXEL_PACK_BUFFER, buffer);
    if (g->samples) resolve(g);
    p_BindFramebuffer(GL_READ_FRAMEBUFFER, g->samples ? g->resolve_fbo : g->draw_fbo);
    p_PixelStorei(GL_PACK_ALIGNMENT, 4);
    if (!g->first) pack_from(0, 0, 0);
    p_PixelStorei(GL_PACK_REVERSE_ROW_ORDER_ANGLE, 1);
    p_ReadPixels(0, 0, g->width, g->height, GL_RGBA, GL_UNSIGNED_BYTE, to);
    p_PixelStorei(GL_PACK_REVERSE_ROW_ORDER_ANGLE, 0);
    p_PixelStorei(GL_PACK_ALIGNMENT, g->pack_alignment);
    if (!g->first) pack_from(g->pack_row_length, g->pack_skip_rows, g->pack_skip_pixels);
    p_BindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)pack);
    rebind(g);
}

FN(bfPixels) {
    size_t bytes = (size_t)c->g->width * (size_t)c->g->height * 4;
    uint8_t *copy = calloc(1, bytes);
    if (!copy) return JS_ThrowOutOfMemory(c->ctx);
    read_default(c->g, 0, copy);
    JSValue out = JS_NewArrayBufferCopy(c->ctx, copy, bytes);
    free(copy);
    return out;
}
FN(bfPresent) { c->g->presented = 1; DONE; }

#define SHARED_METHODS(X) \
    X(activeTexture) X(attachShader) X(bindAttribLocation) X(bindBuffer) X(bindFramebuffer) X(bindRenderbuffer) X(bindTexture) \
    X(blendColor) X(blendEquation) X(blendEquationSeparate) X(blendFunc) X(blendFuncSeparate) X(bufferData) X(bufferSubData) \
    X(checkFramebufferStatus) X(clear) X(clearColor) X(clearDepth) X(clearStencil) X(colorMask) X(compileShader) \
    X(compressedTexImage2D) X(compressedTexSubImage2D) X(copyTexImage2D) X(copyTexSubImage2D) X(createBuffer) \
    X(createFramebuffer) X(createProgram) X(createRenderbuffer) X(createShader) X(createTexture) X(cullFace) X(deleteBuffer) \
    X(deleteFramebuffer) X(deleteProgram) X(deleteRenderbuffer) X(deleteShader) X(deleteTexture) X(depthFunc) X(depthMask) \
    X(depthRange) X(detachShader) X(disable) X(disableVertexAttribArray) X(drawArrays) X(drawElements) X(enable) \
    X(enableVertexAttribArray) X(finish) X(flush) X(framebufferRenderbuffer) X(framebufferTexture2D) X(frontFace) \
    X(generateMipmap) X(getActiveAttrib) X(getActiveUniform) X(getAttachedShaders) X(getAttribLocation) X(getBufferParameter) \
    X(getContextAttributes) X(getError) X(getExtension) X(getFramebufferAttachmentParameter) X(getParameter) \
    X(getProgramInfoLog) X(getProgramParameter) X(getRenderbufferParameter) X(getShaderInfoLog) X(getShaderParameter) \
    X(getShaderPrecisionFormat) X(getShaderSource) X(getSupportedExtensions) X(getTexParameter) X(getUniform) \
    X(getUniformLocation) X(getVertexAttrib) X(getVertexAttribOffset) X(hint) X(isBuffer) X(isContextLost) X(isEnabled) \
    X(isFramebuffer) X(isProgram) X(isRenderbuffer) X(isShader) X(isTexture) X(lineWidth) X(linkProgram) X(pixelStorei) \
    X(polygonOffset) X(readPixels) X(renderbufferStorage) X(sampleCoverage) X(scissor) X(shaderSource) X(stencilFunc) \
    X(stencilFuncSeparate) X(stencilMask) X(stencilMaskSeparate) X(stencilOp) X(stencilOpSeparate) X(texImage2D) \
    X(texParameterf) X(texParameteri) X(texSubImage2D) X(uniform1f) X(uniform1fv) X(uniform1i) X(uniform1iv) X(uniform2f) \
    X(uniform2fv) X(uniform2i) X(uniform2iv) X(uniform3f) X(uniform3fv) X(uniform3i) X(uniform3iv) X(uniform4f) X(uniform4fv) \
    X(uniform4i) X(uniform4iv) X(uniformMatrix2fv) X(uniformMatrix3fv) X(uniformMatrix4fv) X(useProgram) X(validateProgram) \
    X(vertexAttrib1f) X(vertexAttrib1fv) X(vertexAttrib2f) X(vertexAttrib2fv) X(vertexAttrib3f) X(vertexAttrib3fv) \
    X(vertexAttrib4f) X(vertexAttrib4fv) X(vertexAttribPointer) X(viewport) X(bfPixels) X(bfPresent) X(bfResize)

#define SECOND_METHODS(X) \
    X(bindBufferBase) X(bindBufferRange) X(bindVertexArray) X(blitFramebuffer) X(clearBufferfv) X(clearBufferiv) \
    X(clearBufferuiv) X(compressedTexImage3D) X(compressedTexSubImage3D) X(copyTexSubImage3D) X(createVertexArray) \
    X(deleteVertexArray) X(drawArraysInstanced) X(drawBuffers) X(drawElementsInstanced) X(framebufferTextureLayer) \
    X(getBufferSubData) X(getUniformBlockIndex) X(invalidateFramebuffer) X(isVertexArray) X(readBuffer) \
    X(renderbufferStorageMultisample) X(texImage3D) X(texStorage2D) X(texStorage3D) X(texSubImage3D) X(uniform1ui) \
    X(uniform1uiv) X(uniform2ui) X(uniform2uiv) X(uniform3ui) X(uniform3uiv) X(uniform4ui) X(uniform4uiv) X(uniformBlockBinding) \
    X(vertexAttribDivisor) X(vertexAttribIPointer)

typedef JSValue Method(Call *);
#define METHOD_ENTRY(name) {#name, w_##name},
#define METHOD_PLACE(name) AT_##name,
enum { SHARED_METHODS(METHOD_PLACE) SHARED_COUNT, BEFORE_SECOND = SHARED_COUNT - 1, SECOND_METHODS(METHOD_PLACE) METHOD_COUNT };
static const struct { const char *name; Method *run; } TABLE[] = {SHARED_METHODS(METHOD_ENTRY) SECOND_METHODS(METHOD_ENTRY)};

static const char *const MISSING[] = {
    "beginQuery", "beginTransformFeedback", "bindSampler", "bindTransformFeedback", "clearBufferfi", "clientWaitSync",
    "copyBufferSubData", "createQuery", "createSampler", "createTransformFeedback", "deleteQuery", "deleteSampler",
    "deleteSync", "deleteTransformFeedback", "drawRangeElements", "endQuery", "endTransformFeedback", "fenceSync",
    "getActiveUniformBlockName", "getActiveUniformBlockParameter", "getActiveUniforms", "getFragDataLocation",
    "getIndexedParameter", "getInternalformatParameter", "getQuery", "getQueryParameter", "getSamplerParameter",
    "getSyncParameter", "getTransformFeedbackVarying", "getUniformIndices", "invalidateSubFramebuffer", "isQuery", "isSampler",
    "isSync", "isTransformFeedback", "pauseTransformFeedback", "resumeTransformFeedback", "samplerParameterf",
    "samplerParameteri", "transformFeedbackVaryings", "uniformMatrix2x3fv", "uniformMatrix2x4fv", "uniformMatrix3x2fv",
    "uniformMatrix3x4fv", "uniformMatrix4x2fv", "uniformMatrix4x3fv", "vertexAttribI4i", "vertexAttribI4iv", "vertexAttribI4ui",
    "vertexAttribI4uiv", "waitSync",
};
enum { MISSING_COUNT = sizeof MISSING / sizeof *MISSING };

static JSValue dispatch(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv, int magic) {
    BfGlHost *h = bfgl_host_of(ctx);
    BfGl *g = JS_GetOpaque(self, h->first_class);
    if (!g) g = JS_GetOpaque2(ctx, self, h->context_class);
    if (!g) return JS_EXCEPTION;
    make_current(g);
    Call c = {g, ctx, argc, argv, self, TABLE[magic].name};
    JSValue out = TABLE[magic].run(&c);
    if (JS_IsException(out)) return out;
    check_error(g, TABLE[magic].name);
    return out;
}

static JSValue run_extension(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv, int magic, JSValueConst *data) {
    (void)self;
    return dispatch(ctx, data[0], argc, argv, magic);
}

static int method_at(const char *name) {
    int at = 0;
    while (strcmp(TABLE[at].name, name)) at++;
    return at;
}

static JSValue extension_object(Call *c, const Extension *e) {
    JSValue out = JS_NewObject(c->ctx);
    for (int k = 0; k < 17 && e->constants[k].name; k++)
        JS_SetPropertyStr(c->ctx, out, e->constants[k].name, JS_NewInt32(c->ctx, e->constants[k].value));
    for (int k = 0; k < 4 && e->methods[k].name; k++)
        JS_SetPropertyStr(c->ctx, out, e->methods[k].name, JS_NewCFunctionData(c->ctx, run_extension, 0, method_at(e->methods[k].method), 1, &c->self));
    return out;
}

static JSValue missing(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv, int magic) {
    (void)self; (void)argc; (void)argv;
    return JS_ThrowTypeError(ctx, "WebGL %s is not implemented", MISSING[magic]);
}

static int wants(JSContext *ctx, JSValueConst options, const char *key, int fallback) {
    if (!JS_IsObject(options)) return fallback;
    JSValue v = JS_GetPropertyStr(ctx, options, key);
    int out = absent(v) ? fallback : JS_ToBool(ctx, v) > 0;
    JS_FreeValue(ctx, v);
    return out;
}

static void destroy_context(BfGl *g) {
    for (Thing *thing = g->things; thing; thing = thing->next) thing->g = NULL;
    for (int i = 0; i < EXTENSION_COUNT; i++) JS_FreeValue(g->host->ctx, g->extensions[i]);
    p_eglDestroyContext(display, g->context);
    free(g->charges);
    free(g);
}

static int load_angle(char *message, size_t capacity);

static JSValue create_context(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfGlHost *host = bfgl_host_of(ctx);
    int32_t w = 0, h = 0;
    int64_t node = 0;
    char message[1400] = "";
    JSValueConst options = argc > 3 ? argv[3] : JS_UNDEFINED;
    (void)self;
    int first = argc > 4 && JS_ToBool(ctx, argv[4]) > 0;
    if (argc < 3 || JS_ToInt32(ctx, &w, argv[0]) || JS_ToInt32(ctx, &h, argv[1]) || JS_ToInt64(ctx, &node, argv[2])) return JS_ThrowTypeError(ctx, "a WebGL canvas needs a size");
    w = w > 0 ? w : 1;
    h = h > 0 ? h : 1;
    if (!size_is_good(w, h)) return size_fault(ctx, w, h);
    int alpha = wants(ctx, options, "alpha", 1), depth = wants(ctx, options, "depth", 1), stencil = wants(ctx, options, "stencil", 0);
    int premultiplied = wants(ctx, options, "premultipliedAlpha", 1), antialias = wants(ctx, options, "antialias", 1), preserve = wants(ctx, options, "preserveDrawingBuffer", 0);
    if (host->count >= MOST_CONTEXTS) return JS_ThrowRangeError(ctx, "a film can have %d WebGL canvases at most", MOST_CONTEXTS);
    hold(host);
    if (!load_angle(message, sizeof message)) return JS_ThrowPlainError(ctx, "%s", message);
    if (slow_gpu && !host->count) note(host, "warning", "webgl-slow", "No GPU is available for WebGL, so the processor draws it. This is slower");
    BfGl *g = calloc(1, sizeof *g);
    if (!g) return JS_ThrowOutOfMemory(ctx);
    const EGLint attributes[] = {EGL_CONTEXT_MAJOR_VERSION, first ? 2 : 3, EGL_CONTEXT_MINOR_VERSION, 0, EGL_CONTEXT_OPENGL_BACKWARDS_COMPATIBLE_ANGLE, EGL_FALSE, EGL_CONTEXT_WEBGL_COMPATIBILITY_ANGLE, EGL_TRUE,
        EGL_ROBUST_RESOURCE_INITIALIZATION_ANGLE, EGL_TRUE, EGL_CONTEXT_CLIENT_ARRAYS_ENABLED_ANGLE, EGL_FALSE,
        keeps_programs ? EGL_CONTEXT_PROGRAM_BINARY_CACHE_ENABLED_ANGLE : EGL_NONE, EGL_TRUE, EGL_NONE};
    g->context = p_eglCreateContext(display, config, EGL_NO_CONTEXT, attributes);
    if (g->context == EGL_NO_CONTEXT) {
        free(g);
        return JS_ThrowPlainError(ctx, "the GPU could not make a WebGL context (0x%x)", p_eglGetError());
    }
    g->host = host;
    g->first = first;
    for (int i = 0; i < EXTENSION_ROOM; i++) g->extensions[i] = JS_UNDEFINED;
    g->node = (uint64_t)node;
    g->width = w;
    g->height = h;
    g->alpha = alpha;
    g->depth = depth;
    g->stencil = stencil;
    g->premultiplied = premultiplied;
    g->antialias = antialias;
    g->preserve = preserve;
    g->alignment = g->pack_alignment = 4;
    g->colorspace = UNPACK_COLORSPACE_CONVERSION_WEBGL + 1;
    make_current(g);
    if (first) for (int i = 0; i < FIRST_NEED_COUNT; i++) p_RequestExtension(FIRST_NEEDS[i]);
    GLint most = bound(GL_MAX_SAMPLES);
    g->samples = g->antialias ? (most < 4 ? most : 4) : 0;
    p_RequestExtension("GL_ANGLE_pack_reverse_row_order");
    p_RequestExtension("GL_KHR_debug");
    if (p_DebugMessageCallback) {
        p_Enable(GL_DEBUG_OUTPUT_ANGLE);
        p_Enable(GL_DEBUG_OUTPUT_SYNCHRONOUS_ANGLE);
        p_DebugMessageCallback(keep_message, g);
    }
    int ready = charge_canvas(g) && build_default(g);
    if (!ready) {
        forget_charge(g, RENDERBUFFER, 0);
        p_eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        host->current = NULL;
        destroy_context(g);
        return JS_ThrowPlainError(ctx, "a WebGL canvas of %d x %d is not possible", w, h);
    }
    p_Viewport(0, 0, g->width, g->height);
    p_Scissor(0, 0, g->width, g->height);
    while (p_GetError() != GL_NO_ERROR) {}
    g->message[0] = 0;
    g->next = host->contexts;
    host->contexts = g;
    host->count++;
    JSValue v = JS_NewObjectClass(ctx, first ? host->first_class : host->context_class);
    if (!JS_IsException(v)) JS_SetOpaque(v, g);
    return v;
}

static void define_class(JSContext *ctx, JSClassID *id, const char *name, JSClassFinalizer *finalizer) {
    JSRuntime *rt = JS_GetRuntime(ctx);
    JSClassDef def = {name, .finalizer = finalizer};
    JS_NewClassID(rt, id);
    JS_NewClass(rt, *id, &def);
    JS_SetClassProto(ctx, *id, JS_NewObject(ctx));
}

static JSValue build_prototype(JSContext *ctx, JSClassID class, int second) {
    JSValue proto = JS_GetClassProto(ctx, class);
    for (int i = 0; i < (second ? METHOD_COUNT : SHARED_COUNT); i++)
        JS_SetPropertyStr(ctx, proto, TABLE[i].name, JS_NewCFunctionMagic(ctx, dispatch, TABLE[i].name, 0, JS_CFUNC_generic_magic, i));
    for (int i = 0; second && i < MISSING_COUNT; i++)
        JS_SetPropertyStr(ctx, proto, MISSING[i], JS_NewCFunctionMagic(ctx, missing, MISSING[i], 0, JS_CFUNC_generic_magic, i));
#define K(name, value) JS_SetPropertyStr(ctx, proto, #name, JS_NewInt64(ctx, value));
#define K2(name, value) if (second) K(name, value)
#include "constants.inc"
    K(UNPACK_FLIP_Y_WEBGL, 0x9240) K(UNPACK_PREMULTIPLY_ALPHA_WEBGL, 0x9241) K(CONTEXT_LOST_WEBGL, 0x9242)
    K(UNPACK_COLORSPACE_CONVERSION_WEBGL, 0x9243) K(BROWSER_DEFAULT_WEBGL, 0x9244)
    return proto;
}

static JSValue webgl_prototype(JSContext *ctx, JSValueConst self, int argc, JSValueConst *argv) {
    BfGlHost *h = bfgl_host_of(ctx);
    int first = argc > 0 && JS_ToBool(ctx, argv[0]) > 0;
    (void)self;
    if (!h->registered) {
        h->registered = 1;
        define_class(ctx, &h->context_class, "WebGL2RenderingContext", NULL);
        define_class(ctx, &h->first_class, "WebGLRenderingContext", NULL);
        define_class(ctx, &h->location_class, "WebGLUniformLocation", NULL);
        for (int i = 0; i < KINDS; i++) define_class(ctx, &h->kind_class[i], KIND_NAMES[i], free_thing);
    }
    return build_prototype(ctx, first ? h->first_class : h->context_class, !first);
}

BfGlHost *bfgl_open(JSContext *ctx, JSValueConst bf) {
    BfGlHost *h = calloc(1, sizeof *h);
    if (!h) return NULL;
    h->ctx = ctx;
    h->bf = bf;
    JS_SetPropertyStr(ctx, bf, "webglPrototype", JS_NewCFunction(ctx, webgl_prototype, "webglPrototype", 1));
    JS_SetPropertyStr(ctx, bf, "createWebGL", JS_NewCFunction(ctx, create_context, "createWebGL", 5));
    return h;
}

void bfgl_close(BfGlHost *h) {
    if (!h) return;
    if (h->contexts) {
        hold(h);
        p_eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        h->current = NULL;
    }
    while (h->contexts) {
        BfGl *g = h->contexts;
        h->contexts = g->next;
        destroy_context(g);
    }
    bfgl_rest(h);
    while (h->frames) {
        Frame *f = h->frames;
        h->frames = f->next;
        free(f->pixels);
        free(f);
    }
    free(h);
}

static Frame *take_frame(BfGl *g) {
    BfGlHost *h = g->host;
    Frame *found = NULL;
    for (Frame **at = &h->frames; *at;) {
        Frame *f = *at;
        if (f->refs) at = &f->next;
        else if (!found && f->width == g->width && f->height == g->height) {
            found = f;
            at = &f->next;
        } else if (f->width != g->width || f->height != g->height) {
            int wanted = 0;
            for (BfGl *each = h->contexts; each; each = each->next) wanted |= each->width == f->width && each->height == f->height;
            if (wanted) {
                at = &f->next;
                continue;
            }
            *at = f->next;
            free(f->pixels);
            free(f);
        } else at = &f->next;
    }
    if (!found) {
        found = calloc(1, sizeof *found);
        if (!found) return NULL;
        found->pixels = malloc((size_t)g->width * (size_t)g->height * 4);
        if (!found->pixels) {
            free(found);
            return NULL;
        }
        found->width = g->width;
        found->height = g->height;
        found->next = h->frames;
        h->frames = found;
    }
    found->opaque = !g->alpha;
    found->premultiplied = g->premultiplied;
    found->refs = 1;
    return found;
}

static int collect(BfGl *g, Reading *r) {
    if (!r->frame) return 1;
    size_t bytes = (size_t)r->frame->width * (size_t)r->frame->height * 4;
    GLint pack = bound(GL_PIXEL_PACK_BUFFER_BINDING);
    p_BindBuffer(GL_PIXEL_PACK_BUFFER, r->buffer);
    void *from = FOR(g, MapBufferRange)(GL_PIXEL_PACK_BUFFER, 0, (GLsizeiptr)bytes, GL_MAP_READ_BIT);
    if (from) {
        memcpy(r->frame->pixels, from, bytes);
        FOR(g, UnmapBuffer)(GL_PIXEL_PACK_BUFFER);
    } else memset(r->frame->pixels, 0, bytes);
    p_BindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)pack);
    drop_frame(r->frame);
    r->frame = NULL;
    return from != NULL;
}

uint64_t bfgl_shoot(BfGlHost *h, uint64_t node) {
    BfGl *g = h ? h->contexts : NULL;
    while (g && g->node != node) g = g->next;
    if (!g) return 0;
    if (g->touched || !g->last) {
        if (!g->touched) return 0;
        make_current(g);
        Reading *r = &g->ring[g->ring_at++ % RING];
        if (!collect(g, r)) h->lost = 1;
        Frame *f = take_frame(g);
        if (!f) return 0;
        size_t bytes = (size_t)g->width * (size_t)g->height * 4;
        if (!r->buffer) p_GenBuffers(1, &r->buffer);
        if (r->bytes != bytes) {
            GLint pack = bound(GL_PIXEL_PACK_BUFFER_BINDING);
            p_BindBuffer(GL_PIXEL_PACK_BUFFER, r->buffer);
            p_BufferData(GL_PIXEL_PACK_BUFFER, (GLsizeiptr)bytes, NULL, g->first ? GL_STREAM_DRAW : GL_STREAM_READ);
            p_BindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)pack);
            r->bytes = bytes;
        }
        read_default(g, r->buffer, NULL);
        p_Flush();
        if (p_GetError() != GL_NO_ERROR) h->lost = 1;
        r->frame = f;
        drop_frame(g->last);
        g->last = f;
        f->refs++;
        g->touched = 0;
    }
    g->last->refs++;
    return (uint64_t)(uintptr_t)g->last;
}

uint32_t bfgl_settle(BfGlHost *h) {
    if (!h) return 1;
    for (BfGl *g = h->contexts; g; g = g->next)
        for (int i = 0; i < RING; i++) {
            if (!g->ring[i].frame) continue;
            make_current(g);
            if (!collect(g, &g->ring[i])) h->lost = 1;
        }
    return !h->lost;
}

uint64_t bfgl_frame_bytes(BfGlHost *h) {
    uint64_t total = 0;
    for (BfGl *g = h ? h->contexts : NULL; g; g = g->next) total += (uint64_t)g->width * (uint64_t)g->height * 4;
    return total;
}

void bfgl_release(BfGlHost *h, uint64_t frame) {
    (void)h;
    drop_frame((Frame *)(uintptr_t)frame);
}

uint64_t bfgl_frame_size(uint64_t frame) {
    Frame *f = (Frame *)(uintptr_t)frame;
    return f ? (uint64_t)f->width << 32 | (uint64_t)f->height : 0;
}

void bfgl_copy_frame(uint64_t frame, uint8_t *restrict out, size_t length) {
    const Frame *f = (const Frame *)(uintptr_t)frame;
    const uint8_t *restrict in = f->pixels;
    size_t count = (size_t)f->width * (size_t)f->height;
    if (length / 4 < count) count = length / 4;
    if (f->opaque) {
        for (size_t i = 0; i < count; i++) {
            out[i * 4] = in[i * 4 + 2];
            out[i * 4 + 1] = in[i * 4 + 1];
            out[i * 4 + 2] = in[i * 4];
            out[i * 4 + 3] = 255;
        }
        return;
    }
    if (f->premultiplied) {
        for (size_t i = 0; i < count; i++) {
            uint8_t r = in[i * 4], g = in[i * 4 + 1], b = in[i * 4 + 2], a = in[i * 4 + 3];
            out[i * 4] = b < a ? b : a;
            out[i * 4 + 1] = g < a ? g : a;
            out[i * 4 + 2] = r < a ? r : a;
            out[i * 4 + 3] = a;
        }
        return;
    }
    for (size_t i = 0; i < count; i++) {
        unsigned a = in[i * 4 + 3];
        out[i * 4] = (uint8_t)((in[i * 4 + 2] * a + 127) / 255);
        out[i * 4 + 1] = (uint8_t)((in[i * 4 + 1] * a + 127) / 255);
        out[i * 4 + 2] = (uint8_t)((in[i * 4] * a + 127) / 255);
        out[i * 4 + 3] = (uint8_t)a;
    }
}

void bfgl_prefer(const uint8_t *folder, size_t length, uint32_t warp) {
    lock_on(&gpu);
    choose_folder(chosen_folder, folder, length);
    prefer_warp = (int)warp;
    lock_off(&gpu);
}

static int fail(char *message, size_t capacity, const char *stage, unsigned code) {
    snprintf(message, capacity, "WebGL could not start: %s failed (0x%x)", stage, code);
    return 0;
}

#if defined(_WIN32)
static EGLDisplay start_display(int slow) {
    const EGLint platform[] = {EGL_PLATFORM_ANGLE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_TYPE_D3D11_ANGLE, EGL_PLATFORM_ANGLE_DEVICE_TYPE_ANGLE,
        slow ? EGL_PLATFORM_ANGLE_DEVICE_TYPE_D3D_WARP_ANGLE : EGL_PLATFORM_ANGLE_DEVICE_TYPE_HARDWARE_ANGLE, EGL_NONE};
    EGLDisplay d = p_eglGetPlatformDisplayEXT(EGL_PLATFORM_ANGLE_ANGLE, EGL_DEFAULT_DISPLAY, platform);
    return d != EGL_NO_DISPLAY && p_eglInitialize(d, NULL, NULL) ? d : EGL_NO_DISPLAY;
}
#else
#if defined(__linux__)
static int has_graphics_card(const PathChar *folder) {
    enum { INSTANCE_WISH = 1, MOST_CARDS = 16, FIRST_CARD_TYPE = 1, LAST_CARD_TYPE = 3, TYPE_AT = 4 };
    struct { int kind; const void *next; uint32_t flags; const void *application; uint32_t layer_count; const void *layers; uint32_t extension_count; const void *extensions; } wish = {INSTANCE_WISH};
    void *vulkan = open_library(folder, "libvulkan.so.1"), *instance = NULL, *cards[MOST_CARDS];
    if (!vulkan) return 0;
    int (*create)(const void *, const void *, void **) = symbol_of(vulkan, "vkCreateInstance");
    int (*list)(void *, uint32_t *, void **) = symbol_of(vulkan, "vkEnumeratePhysicalDevices");
    void (*describe)(void *, uint32_t *) = symbol_of(vulkan, "vkGetPhysicalDeviceProperties");
    void (*destroy)(void *, const void *) = symbol_of(vulkan, "vkDestroyInstance");
    if (!create || !list || !describe || !destroy || create(&wish, NULL, &instance)) return 0;
    uint32_t count = MOST_CARDS, facts[512];
    int found = 0;
    if (list(instance, &count, cards) < 0) count = 0;
    for (uint32_t i = 0; i < count; i++) {
        describe(cards[i], facts);
        found |= facts[TYPE_AT] >= FIRST_CARD_TYPE && facts[TYPE_AT] <= LAST_CARD_TYPE;
    }
    destroy(instance, NULL);
    return found;
}
#else
static int has_graphics_card(const PathChar *folder) { return 1; }
#endif

static EGLDisplay start_display(int slow) {
    const EGLint vulkan[] = {EGL_PLATFORM_ANGLE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_TYPE_VULKAN_ANGLE, EGL_PLATFORM_ANGLE_NATIVE_PLATFORM_TYPE_ANGLE, EGL_PLATFORM_VULKAN_DISPLAY_MODE_HEADLESS_ANGLE, EGL_NONE};
    const EGLint metal[] = {EGL_PLATFORM_ANGLE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_TYPE_METAL_ANGLE, EGL_NONE};
    PathChar folder[1100];
    if (!find_folder(chosen_folder, folder, 1100)) return EGL_NO_DISPLAY;
    if (slow) use_software_driver(folder);
    else if (!has_graphics_card(folder)) return EGL_NO_DISPLAY;
    EGLDisplay d = p_eglGetPlatformDisplayEXT(EGL_PLATFORM_ANGLE_ANGLE, EGL_DEFAULT_DISPLAY, slow ? vulkan : LIBRARY_NAME(vulkan, vulkan, metal));
    return d != EGL_NO_DISPLAY && p_eglInitialize(d, NULL, NULL) ? d : EGL_NO_DISPLAY;
}
#endif

static int start_program_cache(EGLDisplay d) {
    PFNEGLQUERYSTRINGPROC query = (PFNEGLQUERYSTRINGPROC)(void *)p_eglGetProcAddress("eglQueryString");
    PFNEGLPROGRAMCACHERESIZEANGLEPROC resize = (PFNEGLPROGRAMCACHERESIZEANGLEPROC)(void *)p_eglGetProcAddress("eglProgramCacheResizeANGLE");
    if (!query || !resize || !listed(query(d, EGL_EXTENSIONS), "EGL_ANGLE_program_cache_control")) return 0;
    resize(d, PROGRAM_CACHE_BYTES, EGL_PROGRAM_CACHE_RESIZE_ANGLE);
    return 1;
}

static int load_angle(char *message, size_t capacity) {
    PathChar folder[1100];
    if (display) return 1;
    if (!find_folder(chosen_folder, folder, 1100)) return fail(message, capacity, "the program folder", system_error());
#if defined(_WIN32)
    static const wchar_t *const SYSTEM[] = {L"dxgi.dll", L"d3d11.dll", L"d3d9.dll", L"d3dcompiler_47.dll"};
    for (int i = 0; i < 4; i++) LoadLibraryExW(SYSTEM[i], NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
#endif
    void *gles = open_library(folder, LIBRARY_FILE("libGLESv2.dll", "libGLESv2.so", "libGLESv2.dylib"));
    void *egl = gles ? open_library(folder, LIBRARY_FILE("libEGL.dll", "libEGL.so", "libEGL.dylib")) : NULL;
    if (!egl) {
        tell_missing(message, capacity, "WebGL needs " LIBRARY_NAME("`libEGL.dll` and `libGLESv2.dll`", "`libEGL.so` and `libGLESv2.so`", "`libEGL.dylib` and `libGLESv2.dylib`"), folder);
        return 0;
    }
    p_eglGetProcAddress = (PFNEGLGETPROCADDRESSPROC)symbol_of(egl, "eglGetProcAddress");
    if (!p_eglGetProcAddress) return fail(message, capacity, "eglGetProcAddress", 0);
#define LOAD_EGL(type, name) if (!(p_##name = (type)(void *)p_eglGetProcAddress(#name))) return fail(message, capacity, #name, 0);
#define LOAD_GL(name) if (!(p_##name = (void *)p_eglGetProcAddress("gl" #name))) return fail(message, capacity, "gl" #name, 0);
    EGL_LIST(LOAD_EGL)
    GL_LIST(LOAD_GL)
#define LOAD_FIRST(name, suffix) if (!(first_##name = (void *)p_eglGetProcAddress("gl" #name #suffix))) return fail(message, capacity, "gl" #name #suffix, 0);
    FIRST_LIST(LOAD_FIRST)
    p_RequestExtension = (void *)p_eglGetProcAddress("glRequestExtensionANGLE");
    p_DebugMessageCallback = (void *)p_eglGetProcAddress("glDebugMessageCallbackKHR");
    if (!p_RequestExtension) return fail(message, capacity, "glRequestExtensionANGLE", 0);
    EGLDisplay d = prefer_warp ? EGL_NO_DISPLAY : start_display(0);
    if (d == EGL_NO_DISPLAY) {
        slow_gpu = 1;
        d = start_display(1);
    }
    if (d == EGL_NO_DISPLAY) return fail(message, capacity, "eglInitialize", p_eglGetError());
    const EGLint want[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE};
    EGLint found = 0;
    if (!p_eglChooseConfig(d, want, &config, 1, &found) || !found) return fail(message, capacity, "eglChooseConfig", p_eglGetError());
    keeps_programs = start_program_cache(d);
    display = d;
    return 1;
}
