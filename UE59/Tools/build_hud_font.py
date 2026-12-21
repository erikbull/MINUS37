"""Make MINUS 37's original tabular ammunition numerals. Requires fonttools 4.x."""
from pathlib import Path
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen

# 14 x 24 drawing grid, top left origin. Square shoulders, clipped opposite corners.
# Each slash separates a counter from the exterior contour.
DIGITS = [
    "3,0 13,0 14,1 14,21 11,24 1,24 0,23 0,3 / 4,3 3,4 3,21 10,21 11,20 11,3",
    "7,0 10,0 10,21 14,21 14,24 1,24 1,21 6.5,21 6.5,4 1,7 1,3.5",
    "3,0 13,0 14,1 14,10 3,18 3,21 14,21 14,24 0,24 0,16.5 11,8.5 11,3 4,3 3,4 3,7 0,7 0,3",
    "0,0 13,0 14,1 14,10 12,12 14,14 14,21 11,24 1,24 0,23 0,18 3,18 3,21 10,21 11,20 11,14.5 10,13.5 5,13.5 5,10.5 10,10.5 11,9.5 11,3 0,3",
    "7,0 10.5,0 3.5,15 9,15 9,8 12,8 12,15 14,15 14,18 12,18 12,24 9,24 9,18 0,18 0,15",
    "0,0 14,0 14,3 3,3 3,10 12,10 14,12 14,21 11,24 1,24 0,23 0,18 3,18 3,21 10,21 11,20 11,13 0,13",
    "3,0 14,0 14,3 4,3 3,4 3,10 13,10 14,11 14,21 11,24 1,24 0,23 0,3 / 3,13 3,21 10,21 11,20 11,13",
    "0,0 14,0 14,3 6,24 2.5,24 10.5,3 3,3 3,6 0,6",
    "3,0 13,0 14,1 14,10 12,12 14,14 14,21 11,24 1,24 0,23 0,14 2,12 0,10 0,3 / 4,3 3,4 3,9.5 4,10.5 10,10.5 11,9.5 11,3 / 4,13.5 3,14.5 3,21 10,21 11,20 11,14.5 10,13.5",
    "3,0 13,0 14,1 14,21 11,24 0,24 0,21 10,21 11,20 11,14 1,14 0,13 0,3 / 4,3 3,4 3,11 11,11 11,3",
]


def glyph(shape):
    pen = TTGlyphPen(None)
    for outline in shape.split("/"):
        for i, point in enumerate(outline.split()):
            x, y = map(float, point.split(","))
            (pen.lineTo if i else pen.moveTo)((round(32*(x+1.5)), round(32*(24-y))))
        if outline.strip():
            pen.closePath()
    return pen.glyph()


def build():
    cmap = {48+i: f"d{i}" for i in range(10)}
    glyphs = {".notdef": glyph(""), **{cmap[48+i]: glyph(s) for i, s in enumerate(DIGITS)}}
    fb = FontBuilder(1024, isTTF=True)
    fb.setupGlyphOrder(list(glyphs))
    fb.setupCharacterMap(cmap)
    fb.setupGlyf(glyphs)
    fb.setupHorizontalMetrics({name: (544, getattr(g, "xMin", 0)) for name, g in glyphs.items()})
    fb.setupHorizontalHeader(ascent=896, descent=-128)
    fb.setupNameTable(dict(familyName="Minus37 Gauge", styleName="Regular",
                           fullName="Minus37 Gauge Regular", psName="Minus37Gauge-Regular"))
    fb.setupOS2(sTypoAscender=896, sTypoDescender=-128, usWinAscent=896, usWinDescent=128)
    fb.setupPost()
    fb.font["head"].created = fb.font["head"].modified = 3800000000
    fb.font.recalcTimestamp = False
    fb.save(Path(__file__).resolve().parents[1] / "Content/Runtime/HUD/Gauge.ttf")


if __name__ == "__main__":
    build()
