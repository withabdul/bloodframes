# Fonts and emoji

bloodframes does not use the fonts of the computer. A film looks the same on each machine.

## Bundled fonts

These fonts are in the program. No `@font-face` is necessary.

| Family | Weights | Also used for |
| --- | --- | --- |
| `Inter` | 100 to 900, and italic | `sans-serif`, `system-ui` |
| `Source Serif 4` | 200 to 900, and italic | `serif` |
| `JetBrains Mono` | 100 to 800, and italic | `monospace` |
| `Caveat` | 400 to 700 | `cursive` |
| `Noto Color Emoji` | one | `emoji` |
| `Noto Sans Arabic` | 100 to 900 | Arabic text in any font |
| `Noto Sans Hebrew` | 100 to 900 | Hebrew text in any font |
| `Noto Sans Devanagari` | 100 to 900 | Hindi and other Devanagari text in any font |
| `Noto Sans Thai` | 100 to 900 | Thai text in any font |
| `Noto Sans Math` | one | `math`, and mathematical letters |
| `Noto Sans Symbols` | 100 to 900 | Symbols in any font |
| `Noto Sans Symbols 2` | one | Symbols in any font |

If a character is not in the font of the text, the engine looks in the other fonts of `font-family`, and then in the bundled fonts.

Common names of system fonts get the nearest bundled font and the warning `missing-font`: Arial, Helvetica, Roboto and Segoe UI become Inter; Georgia and Times become Source Serif 4; Courier and Consolas become JetBrains Mono. The widths of the letters are different from the real font.

## Your own fonts

TTF, OTF, WOFF and WOFF2 files work, also variable fonts.

```css
@font-face {
  font-family: "My Font";
  src: url("fonts/my-font.woff2");
  font-weight: 400;
}
.title { font-family: "My Font", sans-serif; }
```

- Write one `@font-face` for each weight. For a variable font, write the range: `font-weight: 100 900`.
- A font of the film with the name of a bundled font, for example `Inter`, replaces the bundled font for its characters and its weights. The bundled font is still used for the others, and for `sans-serif`.
- An address from the web works too, for example `https://cdn.jsdelivr.net/npm/@fontsource/poppins@5.2.7/files/poppins-latin-700-normal.woff2`. A `<link>` to a Google Fonts sheet also works.
- `unicode-range` and `local()` are not used. `font-display` has no effect.

Chinese, Japanese and Korean fonts are large, so they are not bundled. `lint` finds these characters, gives `missing-glyph`, and the hint has an `@font-face` that you can copy. The hint cannot know if Chinese characters without kana are Japanese: for a Japanese film, use `Noto Sans JP`.

## Emoji

Emoji are drawn in colour with Noto Color Emoji. Skin tones, flags and joined emoji work, also in SVG text and in `fillText`. Fonts of a film can have colour glyphs in COLR version 0 and 1. Bitmap and SVG colour fonts give `color-glyph`.

## Right-to-left text

Arabic and Hebrew are shaped and ordered correctly in HTML. Set `dir="rtl"` or `direction: rtl` on the element for the correct alignment. Vertical text does not work.
