"""Build TinyPoly's UI font files from Fusion Pixel Font (10px, proportional).

Fusion Pixel Font by TakWolf, SIL Open Font License 1.1:
https://github.com/TakWolf/fusion-pixel-font

The 2024 releases reserve the font name "Fusion Pixel" (OFL Reserved Font
Name), so the files made here are renamed "TinyPoly Pixel": they are converted
and split (modified) versions. Copyright and license stay as they are.

The language versions (zh_hans, zh_hant, ja, ko) share almost every glyph and
differ only in some CJK ideographs. To keep the repository small TinyPoly ships
one full font (zh_hans) plus small "overlay" fonts that hold only the glyphs
that look different in another language. src/ui/font.c tries the overlay for
the current UI language first, then the full font.

Usage (needs fontTools and brotli: pip install fonttools brotli):
    python tools/make_fonts.py <dir with the 4 font files> assets/fonts

The input directory holds the release files (.otf/.ttf/.woff2) of the 10px
proportional zh_hans, zh_hant, ja and ko versions; their file names must contain
"zh_hans"/"sc", "zh_hant"/"tc", "ja"/"jp" and "ko"/"kr".
"""
import os
import re
import sys

from fontTools.pens.recordingPen import RecordingPen
from fontTools.subset import Options, Subsetter
from fontTools.ttLib import TTFont

BASE = "zh_hans"
OVERLAYS = ("zh_hant", "ja")          # ko only differs in hanja; not worth 1 MB
KEYS = {"zh_hans": {"zhhans", "sc"}, "zh_hant": {"zhhant", "tc"}, "ja": {"ja", "jp"}, "ko": {"ko", "kr"}}
EXTS = (".otf", ".ttf", ".woff2", ".woff")
OUT = "tinypoly-pixel-10-{}{}.otf"
FAMILY = "TinyPoly Pixel 10"


def find(src, lang):
    for name in sorted(os.listdir(src)):
        low = name.lower().replace("-", "_")
        if not low.endswith(EXTS):
            continue
        tokens = set(re.split(r"[^a-z]+", low.replace("zh_hans", "zhhans").replace("zh_hant", "zhhant")))
        if tokens & KEYS[lang]:
            return os.path.join(src, name)
    sys.exit(f"no {lang} font in {src}")


def rename(font, lang):
    """Drop the reserved name: family "TinyPoly Pixel 10 <lang>" (copyright and license kept)."""
    family = f"{FAMILY} {lang}"
    ps = family.replace(" ", "-") + "-Regular"
    version = font["name"].getDebugName(5) or ""
    names = {1: family, 2: "Regular", 3: f"{ps};{version}", 4: f"{family} Regular", 6: ps}
    table = font["name"]
    table.names = [r for r in table.names if r.nameID not in (16, 17, 21, 22)]
    for rec in table.names:
        if rec.nameID in names:
            rec.string = names[rec.nameID]
    if "CFF " in font:
        cff = font["CFF "].cff
        cff.fontNames = [ps]
        top = cff.topDictIndex[0]
        top.FullName = f"{family} Regular"
        top.FamilyName = family


def load(path, lang):
    f = TTFont(path)
    f.flavor = None
    rename(f, lang)
    return f


def signature(font, cp):
    name = font.getBestCmap().get(cp)
    if name is None:
        return None
    pen = RecordingPen()
    font.getGlyphSet()[name].draw(pen)
    return repr(pen.value), font["hmtx"][name][0]


def subset(font, codepoints, path):
    opts = Options()
    opts.layout_features = []
    opts.name_IDs = ["*"]
    opts.notdef_outline = True
    s = Subsetter(opts)
    s.populate(unicodes=sorted(codepoints))
    s.subset(font)
    font.save(path)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    src, dst = sys.argv[1], sys.argv[2]
    os.makedirs(dst, exist_ok=True)
    base = load(find(src, BASE), BASE)
    base.save(os.path.join(dst, OUT.format(BASE, "")))
    base_cps = set(base.getBestCmap())
    for lang in OVERLAYS:
        f = load(find(src, lang), lang)
        cps = [cp for cp in f.getBestCmap() if cp not in base_cps or signature(f, cp) != signature(base, cp)]
        path = os.path.join(dst, OUT.format(lang, ".overlay"))
        subset(f, cps, path)
        print(f"{lang}: {len(cps)} glyphs differ -> {path} ({os.path.getsize(path)} bytes)")


if __name__ == "__main__":
    main()
