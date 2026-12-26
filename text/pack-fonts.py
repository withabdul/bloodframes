import hashlib
import io
import os
import sys
import urllib.request

from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

GOOGLE_FONTS = "https://raw.githubusercontent.com/google/fonts/d50d12f162efc7bde4ce60f64b03949c56c9f317/ofl"
NOTO_EMOJI = "https://raw.githubusercontent.com/googlefonts/noto-emoji/3f09871afd5de7289104b2feb6192f5c196af32a/2D/fonts"
FOLDER = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fonts")
SIGNS = [(0x2100, 0x23FF), (0x25A0, 0x27FF), (0x2900, 0x2BFF)]
LATIN = [(0x20, 0x17F), (0x1EA0, 0x1EF9), (0x2010, 0x2044), (0x20AC, 0x20AC), (0x2122, 0x2122)]
FULL_WIDTH = {"wdth": 100}
JOINERS = [(0x20, 0x20), (0xA0, 0xA0), (0x200B, 0x200F), (0x25CC, 0x25CC)]
ARABIC = JOINERS + [(0x600, 0x8FF), (0x204F, 0x204F), (0x2E41, 0x2E41), (0xFB50, 0xFDFF), (0xFE70, 0xFEFC), (0x10EC0, 0x10EFF)]
HEBREW = JOINERS + [(0x590, 0x5FF), (0x20AA, 0x20AA), (0xFB1D, 0xFB4F)]
DEVANAGARI = JOINERS + [(0x900, 0x97F), (0x1CD0, 0x1CFF), (0x20B9, 0x20B9), (0x20F0, 0x20F0), (0xA830, 0xA839), (0xA8E0, 0xA8FF), (0x11B00, 0x11B09)]
THAI = JOINERS + [(0xE00, 0xE7F)]

FONTS = [
    {"name": "NotoSansMath", "url": f"{GOOGLE_FONTS}/notosansmath/NotoSansMath-Regular.ttf", "sha256": "3f495fe933c06786e4d5f6d86b8ee70b6753a68ee3b9d87528726de0f6e2c47d", "keep": SIGNS + [(0x1D400, 0x1D7FF)], "features": ["ccmp", "mark", "mkmk"], "drop": ["MATH"]},
    {"name": "NotoSansSymbols", "url": f"{GOOGLE_FONTS}/notosanssymbols/NotoSansSymbols%5Bwght%5D.ttf", "sha256": "f7e7e04b4a24b6c78893d50cbfd2b2f6cae49617ab047bfef668d252adb128f7", "keep": SIGNS + [(0x2400, 0x24FF), (0x1F100, 0x1F1FF)]},
    {"name": "NotoSansSymbols2", "url": f"{GOOGLE_FONTS}/notosanssymbols2/NotoSansSymbols2-Regular.ttf", "sha256": "7d5fb73b7ca67a6798101741f5d280a3d016a56a197afcd4199dbb57b4b82a21", "keep": SIGNS + [(0x2400, 0x243F), (0x2800, 0x28FF), (0x1F000, 0x1FBFF)]},
    {"name": "NotoSansArabic", "url": f"{GOOGLE_FONTS}/notosansarabic/NotoSansArabic%5Bwdth,wght%5D.ttf", "sha256": "63111b5b2e074dd48cc67692e0a2726d86ee94c1c37fe8598257b7b4e87e869e", "keep": ARABIC, "pin": FULL_WIDTH},
    {"name": "NotoSansHebrew", "url": f"{GOOGLE_FONTS}/notosanshebrew/NotoSansHebrew%5Bwdth,wght%5D.ttf", "sha256": "7ef36a2c3593758cdb622e1bdef4f84523e92fbc3ccc667438dd80ff54c2de88", "keep": HEBREW, "pin": FULL_WIDTH},
    {"name": "NotoSansDevanagari", "url": f"{GOOGLE_FONTS}/notosansdevanagari/NotoSansDevanagari%5Bwdth,wght%5D.ttf", "sha256": "14ec4af41f27482216d1c2229f417ff9b1425e1babb014e57d1d40d03229853e", "keep": DEVANAGARI, "pin": FULL_WIDTH},
    {"name": "NotoSansThai", "url": f"{GOOGLE_FONTS}/notosansthai/NotoSansThai%5Bwdth,wght%5D.ttf", "sha256": "5a1c559bb539583c8a1fd99d1c5b9491e5e14478c9cd2bd0970d5c3096cc9ef8", "keep": THAI, "pin": FULL_WIDTH},
    {"name": "Caveat", "url": f"{GOOGLE_FONTS}/caveat/Caveat%5Bwght%5D.ttf", "sha256": "0bdb6b660482d31531b3945849fba5916b3ef8695da7024a9e6b9ee3c4157988", "keep": LATIN, "features": ["kern", "liga", "mark", "mkmk", "ccmp", "locl"]},
    {"name": "NotoColorEmoji", "url": f"{NOTO_EMOJI}/Noto-COLRv1.ttf", "sha256": "b8e25ea68db82f9e4d0aee921f4420be2be39887bd5c893a2ad98710531f9d0c", "whole": True},
]


def download(url, sha256):
    with urllib.request.urlopen(url) as answer:
        data = answer.read()
    if hashlib.sha256(data).hexdigest() != sha256:
        sys.exit(f"{url} has a wrong hash")
    return data


def pinned(font, axes):
    saved = io.BytesIO()
    instancer.instantiateVariableFont(font, axes).save(saved)
    saved.seek(0)
    return TTFont(saved, recalcTimestamp=False)


def characters(font, ranges):
    if ranges is None:
        return set(font.getBestCmap())
    return {code for first, last in ranges for code in range(first, last + 1)}


def reduced(font, recipe):
    options = subset.Options()
    options.hinting = False
    options.layout_features = recipe.get("features", ["*"])
    options.name_IDs = [0, 1, 2, 3, 4, 5, 6, 13, 14]
    options.notdef_outline = True
    options.drop_tables += recipe.get("drop", [])
    worker = subset.Subsetter(options)
    worker.populate(unicodes=characters(font, recipe.get("keep")))
    worker.subset(font)
    return font


def pack(recipe):
    font = TTFont(io.BytesIO(download(recipe["url"], recipe["sha256"])), recalcTimestamp=False)
    if "pin" in recipe:
        font = pinned(font, recipe["pin"])
    if not recipe.get("whole"):
        font = reduced(font, recipe)
    font.flavor = "woff2"
    path = os.path.join(FOLDER, f"{recipe['name']}.woff2")
    font.save(path)
    with open(path, "rb") as file:
        data = file.read()
    print(recipe["name"], len(data), hashlib.sha256(data).hexdigest())


for recipe in FONTS:
    pack(recipe)
