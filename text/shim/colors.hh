namespace {

enum Stroke {
    PAINT_TRANSFORM,
    PAINT_TRANSFORM_END,
    PAINT_CLIP,
    PAINT_CLIP_BOX,
    PAINT_CLIP_END,
    PAINT_COLOR,
    PAINT_LINEAR,
    PAINT_RADIAL,
    PAINT_SWEEP,
    PAINT_GROUP,
    PAINT_GROUP_END,
};

struct Easel {
    Sink sink;
    float scale;

    void add(const float *values, size_t count) {
        if (sink.len + count <= sink.cap) memcpy(sink.out + sink.len, values, count * sizeof(float));
        sink.len += count;
    }

    size_t start(Stroke kind) {
        float head[2] = {(float)kind, 0};
        add(head, 2);
        return sink.len;
    }

    void finish(size_t from) {
        if (sink.len <= sink.cap) sink.out[from - 1] = (float)(sink.len - from);
    }

    template <size_t N>
    void note(Stroke kind, const float (&values)[N]) {
        size_t from = start(kind);
        add(values, N);
        finish(from);
    }

    void note(Stroke kind) { finish(start(kind)); }

    void add_color(hb_bool_t is_foreground, hb_color_t color) {
        float values[5] = {is_foreground ? 1.0f : 0.0f, hb_color_get_red(color) / 255.0f, hb_color_get_green(color) / 255.0f,
                           hb_color_get_blue(color) / 255.0f, hb_color_get_alpha(color) / 255.0f};
        add(values, 5);
    }

    void add_line(hb_color_line_t *line) {
        float spread = (float)hb_color_line_get_extend(line);
        add(&spread, 1);
        unsigned total = hb_color_line_get_color_stops(line, 0, nullptr, nullptr);
        for (unsigned at = 0; at < total; at++) {
            hb_color_stop_t stop;
            unsigned count = 1;
            hb_color_line_get_color_stops(line, at, &count, &stop);
            if (count != 1) return;
            add(&stop.offset, 1);
            add_color(stop.is_foreground, stop.color);
        }
    }

    template <size_t N>
    void note_gradient(Stroke kind, const float (&shape)[N], hb_color_line_t *line) {
        size_t from = start(kind);
        add(shape, N);
        add_line(line);
        finish(from);
    }
};

void paint_transform(hb_paint_funcs_t *, void *d, float xx, float yx, float xy, float yy, float dx, float dy, void *) {
    Easel *easel = (Easel *)d;
    easel->note(PAINT_TRANSFORM, {xx, -yx, -xy, yy, dx * easel->scale, -dy * easel->scale});
}
void paint_transform_end(hb_paint_funcs_t *, void *d, void *) { ((Easel *)d)->note(PAINT_TRANSFORM_END); }

void paint_clip(hb_paint_funcs_t *, void *d, hb_codepoint_t glyph, hb_font_t *font, void *) {
    Easel *easel = (Easel *)d;
    size_t from = easel->start(PAINT_CLIP);
    hb_font_draw_glyph(font, glyph, drawing(), &easel->sink);
    if (easel->sink.len <= easel->sink.cap) {
        for (size_t row = from; row < easel->sink.len; row += 7) {
            for (size_t i = 1; i < 7; i++) easel->sink.out[row + i] *= i % 2 ? easel->scale : -easel->scale;
        }
    }
    easel->finish(from);
}
void paint_clip_box(hb_paint_funcs_t *, void *d, float x0, float y0, float x1, float y1, void *) {
    float k = ((Easel *)d)->scale;
    ((Easel *)d)->note(PAINT_CLIP_BOX, {x0 * k, -y1 * k, x1 * k, -y0 * k});
}
void paint_clip_end(hb_paint_funcs_t *, void *d, void *) { ((Easel *)d)->note(PAINT_CLIP_END); }

void paint_color(hb_paint_funcs_t *, void *d, hb_bool_t is_foreground, hb_color_t color, void *) {
    size_t from = ((Easel *)d)->start(PAINT_COLOR);
    ((Easel *)d)->add_color(is_foreground, color);
    ((Easel *)d)->finish(from);
}
void paint_linear(hb_paint_funcs_t *, void *d, hb_color_line_t *line, float x0, float y0, float x1, float y1, float x2, float y2, void *) {
    float k = ((Easel *)d)->scale;
    ((Easel *)d)->note_gradient(PAINT_LINEAR, {x0 * k, -y0 * k, x1 * k, -y1 * k, x2 * k, -y2 * k}, line);
}
void paint_radial(hb_paint_funcs_t *, void *d, hb_color_line_t *line, float x0, float y0, float r0, float x1, float y1, float r1, void *) {
    float k = ((Easel *)d)->scale;
    ((Easel *)d)->note_gradient(PAINT_RADIAL, {x0 * k, -y0 * k, r0 * k, x1 * k, -y1 * k, r1 * k}, line);
}
void paint_sweep(hb_paint_funcs_t *, void *d, hb_color_line_t *line, float x, float y, float from, float to, void *) {
    float k = ((Easel *)d)->scale;
    ((Easel *)d)->note_gradient(PAINT_SWEEP, {x * k, -y * k, from, to}, line);
}
void paint_group(hb_paint_funcs_t *, void *d, void *) { ((Easel *)d)->note(PAINT_GROUP); }
void paint_group_end(hb_paint_funcs_t *, void *d, hb_paint_composite_mode_t mode, void *) {
    ((Easel *)d)->note(PAINT_GROUP_END, {(float)mode});
}

hb_paint_funcs_t *painting() {
    static hb_paint_funcs_t *shared = [] {
        hb_paint_funcs_t *f = hb_paint_funcs_create();
        hb_paint_funcs_set_push_transform_func(f, paint_transform, nullptr, nullptr);
        hb_paint_funcs_set_pop_transform_func(f, paint_transform_end, nullptr, nullptr);
        hb_paint_funcs_set_push_clip_glyph_func(f, paint_clip, nullptr, nullptr);
        hb_paint_funcs_set_push_clip_rectangle_func(f, paint_clip_box, nullptr, nullptr);
        hb_paint_funcs_set_pop_clip_func(f, paint_clip_end, nullptr, nullptr);
        hb_paint_funcs_set_color_func(f, paint_color, nullptr, nullptr);
        hb_paint_funcs_set_linear_gradient_func(f, paint_linear, nullptr, nullptr);
        hb_paint_funcs_set_radial_gradient_func(f, paint_radial, nullptr, nullptr);
        hb_paint_funcs_set_sweep_gradient_func(f, paint_sweep, nullptr, nullptr);
        hb_paint_funcs_set_push_group_func(f, paint_group, nullptr, nullptr);
        hb_paint_funcs_set_pop_group_func(f, paint_group_end, nullptr, nullptr);
        hb_paint_funcs_make_immutable(f);
        return f;
    }();
    return shared;
}

}
