#include <stddef.h>
#include <stdint.h>

static const uint8_t inter[] = {
#embed "../fonts/Inter.ttf"
};
static const uint8_t inter_italic[] = {
#embed "../fonts/Inter-Italic.ttf"
};
static const uint8_t source_serif[] = {
#embed "../fonts/SourceSerif4.ttf"
};
static const uint8_t source_serif_italic[] = {
#embed "../fonts/SourceSerif4-Italic.ttf"
};
static const uint8_t jetbrains_mono[] = {
#embed "../fonts/JetBrainsMono.ttf"
};
static const uint8_t jetbrains_mono_italic[] = {
#embed "../fonts/JetBrainsMono-Italic.ttf"
};

static const struct {
    const uint8_t *bytes;
    size_t len;
} fonts[] = {
    {inter, sizeof inter},
    {inter_italic, sizeof inter_italic},
    {source_serif, sizeof source_serif},
    {source_serif_italic, sizeof source_serif_italic},
    {jetbrains_mono, sizeof jetbrains_mono},
    {jetbrains_mono_italic, sizeof jetbrains_mono_italic},
};

uint64_t bftext_open(const uint8_t *bytes, size_t len, int32_t borrowed);

uint64_t bftext_bundled(uint32_t index) {
    if (index >= sizeof fonts / sizeof fonts[0]) return 0;
    return bftext_open(fonts[index].bytes, fonts[index].len, 1);
}
