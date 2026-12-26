#include <stddef.h>
#include <stdint.h>
#include <string.h>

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
static const uint8_t math[] = {
#embed "../fonts/NotoSansMath.woff2"
};
static const uint8_t symbols[] = {
#embed "../fonts/NotoSansSymbols.woff2"
};
static const uint8_t more_symbols[] = {
#embed "../fonts/NotoSansSymbols2.woff2"
};
static const uint8_t arabic[] = {
#embed "../fonts/NotoSansArabic.woff2"
};
static const uint8_t hebrew[] = {
#embed "../fonts/NotoSansHebrew.woff2"
};
static const uint8_t devanagari[] = {
#embed "../fonts/NotoSansDevanagari.woff2"
};
static const uint8_t thai[] = {
#embed "../fonts/NotoSansThai.woff2"
};
static const uint8_t caveat[] = {
#embed "../fonts/Caveat.woff2"
};
static const uint8_t color_emoji[] = {
#embed "../fonts/NotoColorEmoji.woff2"
};

struct font {
    const uint8_t *bytes;
    size_t len;
};

static const struct font fonts[] = {
    {inter, sizeof inter},
    {inter_italic, sizeof inter_italic},
    {source_serif, sizeof source_serif},
    {source_serif_italic, sizeof source_serif_italic},
    {jetbrains_mono, sizeof jetbrains_mono},
    {jetbrains_mono_italic, sizeof jetbrains_mono_italic},
};

static const struct font packed[] = {
    {math, sizeof math},
    {symbols, sizeof symbols},
    {more_symbols, sizeof more_symbols},
    {arabic, sizeof arabic},
    {hebrew, sizeof hebrew},
    {devanagari, sizeof devanagari},
    {thai, sizeof thai},
    {caveat, sizeof caveat},
    {color_emoji, sizeof color_emoji},
};

uint64_t bftext_open(const uint8_t *bytes, size_t len, int32_t borrowed);

uint64_t bftext_bundled(uint32_t index) {
    if (index >= sizeof fonts / sizeof fonts[0]) return 0;
    return bftext_open(fonts[index].bytes, fonts[index].len, 1);
}

uint64_t bftext_packed(uint32_t index, uint8_t *out, size_t len) {
    if (index >= sizeof packed / sizeof packed[0]) return 0;
    if (packed[index].len <= len) memcpy(out, packed[index].bytes, packed[index].len);
    return packed[index].len;
}
