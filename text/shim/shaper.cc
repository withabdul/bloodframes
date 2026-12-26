#include "harfbuzz-config.h"
#include "../vendor/harfbuzz/harfbuzz.cc"
#include "../vendor/harfbuzz/hb-ot.h"

namespace {

constexpr int UNIT = 64;

enum { STRIDE = 6 };

struct Look {
    int32_t weight;
    int32_t optical;
    int32_t flags;
};

enum { LOOK_BOLD = 1, LOOK_SLANT = 2, LOOK_PLAIN = 4, LOOK_EVEN = 8 };

hb_font_t *open_font(uint64_t face, Look look) {
    hb_face_t *source = (hb_face_t *)(uintptr_t)face;
    hb_font_t *font = hb_font_create(source);
    int units = (int)hb_face_get_upem(source);
    hb_font_set_scale(font, units * UNIT, units * UNIT);
    hb_variation_t axes[2] = {
        {HB_TAG('w', 'g', 'h', 't'), (float)look.weight},
        {HB_TAG('o', 'p', 's', 'z'), (float)look.optical / 64.0f},
    };
    if (hb_ot_var_has_data(source)) hb_font_set_variations(font, axes, 2);
    if (look.flags & LOOK_BOLD) hb_font_set_synthetic_bold(font, 1.0f / 32, 1.0f / 32, true);
    if (look.flags & LOOK_SLANT) hb_font_set_synthetic_slant(font, 0.25f);
    return font;
}

struct Sink {
    float *out;
    size_t cap;
    size_t len;

    void put(float op, float a, float b, float c, float d, float e, float f) {
        float row[7] = {op, a, b, c, d, e, f};
        if (len + 7 <= cap) memcpy(out + len, row, sizeof row);
        len += 7;
    }
};

void move_to(hb_draw_funcs_t *, void *d, hb_draw_state_t *, float x, float y, void *) {
    ((Sink *)d)->put(0, x, y, 0, 0, 0, 0);
}
void line_to(hb_draw_funcs_t *, void *d, hb_draw_state_t *, float x, float y, void *) {
    ((Sink *)d)->put(1, x, y, 0, 0, 0, 0);
}
void quad_to(hb_draw_funcs_t *, void *d, hb_draw_state_t *, float cx, float cy, float x, float y, void *) {
    ((Sink *)d)->put(2, cx, cy, x, y, 0, 0);
}
void cubic_to(hb_draw_funcs_t *, void *d, hb_draw_state_t *, float ax, float ay, float bx, float by, float x, float y, void *) {
    ((Sink *)d)->put(3, ax, ay, bx, by, x, y);
}
void close_path(hb_draw_funcs_t *, void *d, hb_draw_state_t *, void *) {
    ((Sink *)d)->put(4, 0, 0, 0, 0, 0, 0);
}

hb_draw_funcs_t *drawing() {
    static hb_draw_funcs_t *shared = [] {
        hb_draw_funcs_t *f = hb_draw_funcs_create();
        hb_draw_funcs_set_move_to_func(f, move_to, nullptr, nullptr);
        hb_draw_funcs_set_line_to_func(f, line_to, nullptr, nullptr);
        hb_draw_funcs_set_quadratic_to_func(f, quad_to, nullptr, nullptr);
        hb_draw_funcs_set_cubic_to_func(f, cubic_to, nullptr, nullptr);
        hb_draw_funcs_set_close_path_func(f, close_path, nullptr, nullptr);
        hb_draw_funcs_make_immutable(f);
        return f;
    }();
    return shared;
}

bool has_table(hb_face_t *face, hb_tag_t tag) {
    hb_blob_t *blob = hb_face_reference_table(face, tag);
    bool found = hb_blob_get_length(blob) > 0;
    hb_blob_destroy(blob);
    return found;
}

}

extern "C" {

uint64_t bftext_open(const uint8_t *bytes, size_t len, int32_t borrowed) {
    hb_blob_t *blob = hb_blob_create_or_fail(
        (const char *)bytes, (unsigned)len, borrowed ? HB_MEMORY_MODE_READONLY : HB_MEMORY_MODE_DUPLICATE, nullptr, nullptr);
    if (!blob) return 0;
    hb_face_t *face = hb_face_create_or_fail(blob, 0);
    hb_blob_destroy(blob);
    if (!face) return 0;
    if (hb_face_get_glyph_count(face) == 0 || !has_table(face, HB_TAG('c', 'm', 'a', 'p'))) {
        hb_face_destroy(face);
        return 0;
    }
    hb_face_make_immutable(face);
    return (uint64_t)(uintptr_t)face;
}

void bftext_close(uint64_t face) { hb_face_destroy((hb_face_t *)(uintptr_t)face); }

uint32_t bftext_units(uint64_t face) { return hb_face_get_upem((hb_face_t *)(uintptr_t)face); }

uint32_t bftext_glyph(uint64_t face, uint32_t codepoint) {
    hb_font_t *font = hb_font_create((hb_face_t *)(uintptr_t)face);
    hb_codepoint_t glyph = 0;
    hb_font_get_nominal_glyph(font, codepoint, &glyph);
    hb_font_destroy(font);
    return glyph;
}

int32_t bftext_axis(uint64_t face, uint32_t tag, float *range, size_t len) {
    hb_ot_var_axis_info_t info;
    if (len < 3 || !hb_ot_var_find_axis_info((hb_face_t *)(uintptr_t)face, tag, &info)) return 0;
    range[0] = info.min_value;
    range[1] = info.default_value;
    range[2] = info.max_value;
    return 1;
}

void bftext_metrics(uint64_t face, int32_t weight, int32_t optical, int32_t flags, int32_t *out, size_t len) {
    if (len < 7) return;
    hb_font_t *font = open_font(face, {weight, optical, flags});
    hb_font_extents_t line = {};
    hb_font_get_h_extents(font, &line);
    hb_position_t x_height = 0, cap_height = 0, under = 0, thick = 0;
    hb_ot_metrics_get_position_with_fallback(font, HB_OT_METRICS_TAG_X_HEIGHT, &x_height);
    hb_ot_metrics_get_position_with_fallback(font, HB_OT_METRICS_TAG_CAP_HEIGHT, &cap_height);
    hb_ot_metrics_get_position_with_fallback(font, HB_OT_METRICS_TAG_UNDERLINE_OFFSET, &under);
    hb_ot_metrics_get_position_with_fallback(font, HB_OT_METRICS_TAG_UNDERLINE_SIZE, &thick);
    int32_t values[7] = {line.ascender, -line.descender, line.line_gap, x_height, cap_height, -under, thick};
    memcpy(out, values, sizeof values);
    hb_font_destroy(font);
}

uint32_t bftext_script(uint32_t codepoint) {
    hb_script_t script = hb_unicode_script(hb_unicode_funcs_get_default(), codepoint);
    if (script == HB_SCRIPT_COMMON || script == HB_SCRIPT_INHERITED || script == HB_SCRIPT_UNKNOWN) return 0;
    return (uint32_t)script;
}

uint64_t bftext_shape(uint64_t face, int32_t weight, int32_t optical, int32_t flags,
                      const uint8_t *text, size_t text_len, int32_t *out, size_t out_len) {
    hb_font_t *font = open_font(face, {weight, optical, flags});
    hb_buffer_t *buffer = hb_buffer_create();
    hb_buffer_add_utf8(buffer, (const char *)text, (int)text_len, 0, (int)text_len);
    hb_buffer_set_language(buffer, hb_language_from_string("en", 2));
    hb_buffer_guess_segment_properties(buffer);
    hb_feature_t wanted[5] = {
        {HB_TAG('t', 'n', 'u', 'm'), 1, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END},
        {HB_TAG('l', 'i', 'g', 'a'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END},
        {HB_TAG('c', 'l', 'i', 'g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END},
        {HB_TAG('d', 'l', 'i', 'g'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END},
        {HB_TAG('c', 'a', 'l', 't'), 0, HB_FEATURE_GLOBAL_START, HB_FEATURE_GLOBAL_END},
    };
    unsigned first = flags & LOOK_EVEN ? 0 : 1;
    hb_shape(font, buffer, wanted + first, (flags & LOOK_PLAIN ? 5 : 1) - first);
    unsigned count = 0;
    hb_glyph_info_t *info = hb_buffer_get_glyph_infos(buffer, &count);
    hb_glyph_position_t *pos = hb_buffer_get_glyph_positions(buffer, &count);
    if ((size_t)count * STRIDE <= out_len) {
        for (unsigned i = 0; i < count; i++) {
            int32_t row[STRIDE] = {(int32_t)info[i].codepoint, (int32_t)info[i].cluster, pos[i].x_advance,
                                   pos[i].x_offset, pos[i].y_offset,
                                   (hb_glyph_info_get_glyph_flags(&info[i]) & HB_GLYPH_FLAG_UNSAFE_TO_BREAK) != 0};
            memcpy(out + (size_t)i * STRIDE, row, sizeof row);
        }
    }
    hb_buffer_destroy(buffer);
    hb_font_destroy(font);
    return count;
}

uint64_t bftext_outline(uint64_t face, int32_t weight, int32_t optical, int32_t flags, uint32_t glyph,
                        float *out, size_t out_len) {
    hb_font_t *font = open_font(face, {weight, optical, flags});
    Sink sink = {out, out_len, 0};
    hb_font_draw_glyph(font, glyph, drawing(), &sink);
    hb_font_destroy(font);
    return sink.len;
}

uint32_t bftext_color(uint64_t face) {
    hb_face_t *f = (hb_face_t *)(uintptr_t)face;
    return has_table(f, HB_TAG('C', 'O', 'L', 'R')) || has_table(f, HB_TAG('C', 'B', 'D', 'T')) ||
           has_table(f, HB_TAG('s', 'b', 'i', 'x')) || has_table(f, HB_TAG('S', 'V', 'G', ' '));
}

}
