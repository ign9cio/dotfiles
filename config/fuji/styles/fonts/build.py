"""Rebuild the bundled Fuji Status font after editing its SVG. Requires fonttools."""

from pathlib import Path
from xml.etree import ElementTree

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.svgLib.path import parse_path
from fontTools.ttLib.tables.TupleVariation import TupleVariation


def battery_fill(glyph):
    # Shrink the cell's inner cutout toward its top. Keep the case, status
    # symbol and four TrueType metric points fixed at every charge level.
    outer_end, inner_end = glyph.endPtsOfContours[:2]
    inner = range(outer_end + 1, inner_end + 1)
    top = max(glyph.coordinates[i][1] for i in inner)
    deltas = [(0, 0)] * (len(glyph.coordinates) + 4)
    for i in inner:
        deltas[i] = (0, top - glyph.coordinates[i][1])
    return TupleVariation({"BATT": (0, 1, 1)}, deltas)


def rail_fill(glyph, axis):
    # Slide the slanted right edge back to the left at 0%, keeping the advance.
    deltas = [(0, 0)] * (len(glyph.coordinates) + 4)
    deltas[1] = deltas[2] = (glyph.coordinates[0][0] - glyph.coordinates[1][0], 0)
    return TupleVariation({axis: (-1, -1, 0)}, deltas)


def build(source):
    svg = ElementTree.parse(source).find(".//{*}font")
    face = svg.find("{*}font-face")
    family = face.get("font-family")
    ascent, descent = int(face.get("ascent")), int(face.get("descent"))
    advance = int(svg.get("horiz-adv-x"))
    glyphs = {".notdef": TTGlyphPen(None).glyph()}
    metrics = {".notdef": (advance, 0)}
    cmap = {}
    for entry in svg.findall("{*}glyph"):
        path = entry.find("{*}path")
        name = path.get("id")
        pen = TTGlyphPen(None)
        parse_path(path.get("d"), TransformPen(Cu2QuPen(pen, 0.4), (1, 0, 0, -1, 0, ascent)))
        glyph = pen.glyph()
        # Fit the advance to the visible outline so the bar owns all horizontal spacing.
        bounds = BoundsPen(None)
        glyph.draw(bounds, None)
        left, _, right, _ = bounds.bounds
        glyph.coordinates.translate((-round(left), 0))
        glyphs[name] = glyph
        width = int(entry.get("data-advance", round(right - left)))
        metrics[name] = (width, min(x for x, _ in glyph.coordinates))
        for char in entry.get("unicode") + entry.get("data-aliases", ""):
            cmap[ord(char)] = name

    font = FontBuilder(int(face.get("units-per-em")))
    font.setupGlyphOrder(list(glyphs))
    font.setupCharacterMap(cmap)
    font.setupGlyf(glyphs)
    font.setupHorizontalMetrics(metrics)
    font.setupHorizontalHeader(ascent=ascent, descent=descent)
    font.setupNameTable({
        "familyName": family, "styleName": "Regular", "fullName": family, "psName": svg.get("id"),
    })
    font.setupOS2(
        sTypoAscender=ascent, sTypoDescender=descent, usWinAscent=ascent, usWinDescent=-descent,
    )
    font.setupPost()
    font.setupFvar([
        ("BATT", 0, 0, 100, "Battery charge"),
        ("QUOT", 0, 100, 100, "Weekly quota remaining"),
        ("WEEK", 0, 100, 100, "Time until weekly reset"),
    ], [])
    variations = {name: [battery_fill(glyphs[name])] for name in ("battery", "charging", "plugged")}
    variations["quota-rail"] = [rail_fill(glyphs["quota-rail"], "QUOT")]
    variations["week-rail"] = [rail_fill(glyphs["week-rail"], "WEEK")]
    font.setupGvar(variations)

    # Replace the file atomically: the bar can have the current font mapped.
    output = source.with_suffix(".ttf")
    temp = source.with_suffix(".ttf.tmp")
    font.save(temp)
    temp.replace(output)


if __name__ == "__main__":
    build(Path(__file__).with_name("FujiStatus.svg"))
