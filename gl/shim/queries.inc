static JSValue typed_copy(Call *c, const void *from, int count, JSTypedArrayEnum kind) {
    JSValue buffer = JS_NewArrayBufferCopy(c->ctx, from, (size_t)count * (kind == JS_TYPED_ARRAY_UINT8C ? 1 : 4));
    JSValue view = JS_NewTypedArray(c->ctx, 1, (JSValueConst *)&buffer, kind);
    JS_FreeValue(c->ctx, buffer);
    return view;
}

static JSValue int_array(Call *c, int count, GLenum name) {
    GLint v[4] = {0};
    p_GetIntegerv(name, v);
    return typed_copy(c, v, count, JS_TYPED_ARRAY_INT32);
}

static JSValue float_array(Call *c, int count, GLenum name) {
    GLfloat v[4] = {0};
    p_GetFloatv(name, v);
    return typed_copy(c, v, count, JS_TYPED_ARRAY_FLOAT32);
}

static JSValue one_float(Call *c, GLenum name) {
    GLfloat v = 0;
    p_GetFloatv(name, &v);
    return JS_NewFloat64(c->ctx, v);
}

static JSValue flag_list(Call *c, int count, GLenum name) {
    GLint v[4] = {0};
    p_GetIntegerv(name, v);
    JSValue list = JS_NewArray(c->ctx);
    for (int i = 0; i < count; i++) JS_SetPropertyUint32(c->ctx, list, (uint32_t)i, JS_NewBool(c->ctx, v[i] != 0));
    return list;
}

static JSValue compressed_formats(Call *c) {
    GLint list[128] = {0}, count = bound(GL_NUM_COMPRESSED_TEXTURE_FORMATS);
    if (count > 0 && count <= 128) p_GetIntegerv(GL_COMPRESSED_TEXTURE_FORMATS, list);
    else count = 0;
    return typed_copy(c, list, count, JS_TYPED_ARRAY_UINT32);
}

static JSValue plain_parameter(Call *c, GLenum name) {
    GLint v[16] = {0};
    p_GetIntegerv(name, v);
    return check_error(c->g, c->method) ? JS_NULL : JS_NewInt32(c->ctx, v[0]);
}

FN(getParameter) {
    GLenum name = I(c, 0);
    int *own = own_store(c->g, name);
    if (own && c->g->first && !in_first_version(name)) own = NULL;
    if (name == UNPACK_FLIP_Y_WEBGL || name == UNPACK_PREMULTIPLY_ALPHA_WEBGL) return JS_NewBool(c->ctx, *own);
    if (own) return JS_NewInt32(c->ctx, *own);
    switch (name) {
        case GL_VERSION: return JS_NewString(c->ctx, c->g->first ? "WebGL 1.0 (bloodframes ANGLE)" : "WebGL 2.0 (bloodframes ANGLE)");
        case GL_SHADING_LANGUAGE_VERSION: return JS_NewString(c->ctx, c->g->first ? "WebGL GLSL ES 1.0 (bloodframes ANGLE)" : "WebGL GLSL ES 3.00 (bloodframes ANGLE)");
        case GL_VENDOR: case GL_RENDERER: return JS_NewString(c->ctx, (const char *)p_GetString(name));
        case UNMASKED_VENDOR_WEBGL: return JS_NewString(c->ctx, (const char *)p_GetString(GL_VENDOR));
        case UNMASKED_RENDERER_WEBGL: return JS_NewString(c->ctx, (const char *)p_GetString(GL_RENDERER));
        case GL_VIEWPORT: case GL_SCISSOR_BOX: return int_array(c, 4, name);
        case GL_MAX_VIEWPORT_DIMS: return int_array(c, 2, name);
        case GL_BLEND_COLOR: case GL_COLOR_CLEAR_VALUE: return float_array(c, 4, name);
        case GL_DEPTH_RANGE: case GL_ALIASED_LINE_WIDTH_RANGE: case GL_ALIASED_POINT_SIZE_RANGE: return float_array(c, 2, name);
        case GL_COLOR_WRITEMASK: return flag_list(c, 4, name);
        case GL_COMPRESSED_TEXTURE_FORMATS: return compressed_formats(c);
        case GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT: case GL_MAX_TEXTURE_LOD_BIAS: case GL_DEPTH_CLEAR_VALUE: case GL_LINE_WIDTH:
        case GL_POLYGON_OFFSET_FACTOR: case GL_POLYGON_OFFSET_UNITS: case GL_SAMPLE_COVERAGE_VALUE: return one_float(c, name);
        case GL_BLEND: case GL_CULL_FACE: case GL_DEPTH_TEST: case GL_DEPTH_WRITEMASK: case GL_DITHER: case GL_POLYGON_OFFSET_FILL:
        case GL_RASTERIZER_DISCARD: case GL_SAMPLE_ALPHA_TO_COVERAGE: case GL_SAMPLE_COVERAGE: case GL_SAMPLE_COVERAGE_INVERT:
        case GL_SCISSOR_TEST: case GL_STENCIL_TEST: return JS_NewBool(c->ctx, bound(name) != 0);
        case GL_STENCIL_VALUE_MASK: case GL_STENCIL_BACK_VALUE_MASK: case GL_STENCIL_WRITEMASK: case GL_STENCIL_BACK_WRITEMASK:
            return JS_NewUint32(c->ctx, (uint32_t)bound(name));
        case GL_ARRAY_BUFFER_BINDING: case GL_ELEMENT_ARRAY_BUFFER_BINDING: case GL_UNIFORM_BUFFER_BINDING: case GL_COPY_READ_BUFFER_BINDING:
        case GL_COPY_WRITE_BUFFER_BINDING: case GL_PIXEL_PACK_BUFFER_BINDING: case GL_PIXEL_UNPACK_BUFFER_BINDING: return object_of(c, BUFFER, (GLuint)bound(name));
        case GL_TEXTURE_BINDING_2D: case GL_TEXTURE_BINDING_CUBE_MAP: case GL_TEXTURE_BINDING_3D: case GL_TEXTURE_BINDING_2D_ARRAY: return object_of(c, TEXTURE, (GLuint)bound(name));
        case GL_CURRENT_PROGRAM: return object_of(c, PROGRAM, (GLuint)bound(name));
        case GL_RENDERBUFFER_BINDING: return object_of(c, RENDERBUFFER, (GLuint)bound(name));
        case GL_VERTEX_ARRAY_BINDING: return object_of(c, VERTEX_ARRAY, (GLuint)bound(name));
        case GL_FRAMEBUFFER_BINDING: return object_of(c, FRAMEBUFFER, c->g->draw_binding);
        case GL_READ_FRAMEBUFFER_BINDING: return object_of(c, FRAMEBUFFER, c->g->read_binding);
        default: return plain_parameter(c, name);
    }
}

FN(isEnabled) { return JS_NewBool(c->ctx, p_IsEnabled(I(c, 0))); }
FN(isVertexArray) { GLuint id = id_of(c, 0, VERTEX_ARRAY); return JS_NewBool(c->ctx, id && FOR(c->g, IsVertexArray)(id)); }
#define IS_KIND(js, name, kind) FN(js) { GLuint id = id_of(c, 0, kind); return JS_NewBool(c->ctx, id && p_##name(id)); }
IS_KIND(isBuffer, IsBuffer, BUFFER) IS_KIND(isTexture, IsTexture, TEXTURE) IS_KIND(isProgram, IsProgram, PROGRAM) IS_KIND(isShader, IsShader, SHADER)
IS_KIND(isFramebuffer, IsFramebuffer, FRAMEBUFFER) IS_KIND(isRenderbuffer, IsRenderbuffer, RENDERBUFFER)

FN(getBufferParameter) { GLint v = 0; p_GetBufferParameteriv(I(c, 0), I(c, 1), &v); return JS_NewInt32(c->ctx, v); }
FN(getRenderbufferParameter) { GLint v = 0; p_GetRenderbufferParameteriv(I(c, 0), I(c, 1), &v); return JS_NewInt32(c->ctx, v); }
FN(getTexParameter) {
    GLenum name = I(c, 1);
    GLfloat f = 0;
    GLint v = 0;
    if (name == GL_TEXTURE_MAX_ANISOTROPY_EXT || name == GL_TEXTURE_MIN_LOD || name == GL_TEXTURE_MAX_LOD) {
        p_GetTexParameterfv(I(c, 0), name, &f);
        return JS_NewFloat64(c->ctx, f);
    }
    p_GetTexParameteriv(I(c, 0), name, &v);
    return name == GL_TEXTURE_IMMUTABLE_FORMAT ? JS_NewBool(c->ctx, v != 0) : JS_NewInt32(c->ctx, v);
}

FN(getFramebufferAttachmentParameter) {
    GLenum target = I(c, 0), attachment = I(c, 1), name = I(c, 2);
    GLint v = 0, type = 0;
    if (!(target == GL_READ_FRAMEBUFFER ? c->g->read_binding : c->g->draw_binding)) {
        refuse(c, "No framebuffer is bound");
        return JS_NULL;
    }
    p_GetFramebufferAttachmentParameteriv(target, attachment, name, &v);
    if (name != GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME) return JS_NewInt32(c->ctx, v);
    p_GetFramebufferAttachmentParameteriv(target, attachment, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &type);
    return object_of(c, type == GL_RENDERBUFFER ? RENDERBUFFER : TEXTURE, (GLuint)v);
}

FN(getAttachedShaders) {
    GLuint ids[8];
    GLsizei count = 0;
    p_GetAttachedShaders(id_of(c, 0, PROGRAM), 8, &count, ids);
    JSValue list = JS_NewArray(c->ctx);
    for (GLsizei i = 0; i < count; i++) JS_SetPropertyUint32(c->ctx, list, (uint32_t)i, object_of(c, SHADER, ids[i]));
    return list;
}

FN(getVertexAttrib) {
    GLuint index = (GLuint)I(c, 0);
    GLenum name = I(c, 1);
    if (name == GL_CURRENT_VERTEX_ATTRIB) {
        GLfloat now[4] = {0};
        p_GetVertexAttribfv(index, name, now);
        return typed_copy(c, now, 4, JS_TYPED_ARRAY_FLOAT32);
    }
    GLint v = 0;
    p_GetVertexAttribiv(index, name, &v);
    if (name == GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING) return object_of(c, BUFFER, (GLuint)v);
    if (name == GL_VERTEX_ATTRIB_ARRAY_ENABLED || name == GL_VERTEX_ATTRIB_ARRAY_NORMALIZED || name == GL_VERTEX_ATTRIB_ARRAY_INTEGER) return JS_NewBool(c->ctx, v != 0);
    return JS_NewInt32(c->ctx, v);
}
FN(getVertexAttribOffset) {
    void *at = NULL;
    p_GetVertexAttribPointerv((GLuint)I(c, 0), I(c, 1), &at);
    return JS_NewInt64(c->ctx, (int64_t)(intptr_t)at);
}

typedef struct { char kind; int count; } Shape;

static Shape shape_of(GLenum type) {
    switch (type) {
        case GL_FLOAT: return (Shape){'f', 1};
        case GL_FLOAT_VEC2: return (Shape){'f', 2};
        case GL_FLOAT_VEC3: return (Shape){'f', 3};
        case GL_FLOAT_VEC4: case GL_FLOAT_MAT2: return (Shape){'f', 4};
        case GL_FLOAT_MAT3: return (Shape){'f', 9};
        case GL_FLOAT_MAT4: return (Shape){'f', 16};
        case GL_FLOAT_MAT2x3: case GL_FLOAT_MAT3x2: return (Shape){'f', 6};
        case GL_FLOAT_MAT2x4: case GL_FLOAT_MAT4x2: return (Shape){'f', 8};
        case GL_FLOAT_MAT3x4: case GL_FLOAT_MAT4x3: return (Shape){'f', 12};
        case GL_INT_VEC2: return (Shape){'i', 2};
        case GL_INT_VEC3: return (Shape){'i', 3};
        case GL_INT_VEC4: return (Shape){'i', 4};
        case GL_BOOL: return (Shape){'b', 1};
        case GL_BOOL_VEC2: return (Shape){'b', 2};
        case GL_BOOL_VEC3: return (Shape){'b', 3};
        case GL_BOOL_VEC4: return (Shape){'b', 4};
        case GL_UNSIGNED_INT: return (Shape){'u', 1};
        case GL_UNSIGNED_INT_VEC2: return (Shape){'u', 2};
        case GL_UNSIGNED_INT_VEC3: return (Shape){'u', 3};
        case GL_UNSIGNED_INT_VEC4: return (Shape){'u', 4};
        default: return (Shape){'i', 1};
    }
}

static GLenum uniform_type(GLuint program, GLint at) {
    GLint count = 0;
    p_GetProgramiv(program, GL_ACTIVE_UNIFORMS, &count);
    for (GLint i = 0; i < count; i++) {
        char name[512] = "", item[540];
        GLint size = 0;
        GLenum type = 0;
        p_GetActiveUniform(program, (GLuint)i, sizeof name, NULL, &size, &type, name);
        char *end = strrchr(name, '[');
        if (end && size > 1) *end = 0;
        for (GLint k = 0; k < size; k++) {
            snprintf(item, sizeof item, size > 1 ? "%s[%d]" : "%s", name, k);
            if (p_GetUniformLocation(program, item) == at) return type;
        }
    }
    return 0;
}

FN(getUniform) {
    GLuint program = id_of(c, 0, PROGRAM);
    GLint at = (GLint)(intptr_t)JS_GetOpaque(arg(c, 1), c->g->host->location_class) - 1;
    GLenum type = program && at >= 0 ? uniform_type(program, at) : 0;
    if (!type) return JS_NULL;
    Shape shape = shape_of(type);
    if (shape.kind == 'f') {
        GLfloat v[16] = {0};
        p_GetUniformfv(program, at, v);
        return shape.count == 1 ? JS_NewFloat64(c->ctx, v[0]) : typed_copy(c, v, shape.count, JS_TYPED_ARRAY_FLOAT32);
    }
    GLint v[4] = {0};
    if (shape.kind == 'u') p_GetUniformuiv(program, at, (GLuint *)v);
    else p_GetUniformiv(program, at, v);
    if (shape.kind == 'u') return shape.count == 1 ? JS_NewUint32(c->ctx, (uint32_t)v[0]) : typed_copy(c, v, shape.count, JS_TYPED_ARRAY_UINT32);
    if (shape.kind == 'i') return shape.count == 1 ? JS_NewInt32(c->ctx, v[0]) : typed_copy(c, v, shape.count, JS_TYPED_ARRAY_INT32);
    if (shape.count == 1) return JS_NewBool(c->ctx, v[0] != 0);
    JSValue list = JS_NewArray(c->ctx);
    for (int i = 0; i < shape.count; i++) JS_SetPropertyUint32(c->ctx, list, (uint32_t)i, JS_NewBool(c->ctx, v[i] != 0));
    return list;
}
