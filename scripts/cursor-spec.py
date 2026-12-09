#!/usr/bin/env python3
"""Reads Android's pointer icon resources and prints them for the renderer.

The mouse pointers come from the VectorPointer style in styles.xml, the same
table PointerIcon.getLoadedSystemIcon() uses. Theme colours are resolved with
the default pointer style: black fill, white stroke.

Prints one block per cursor:

    cursor NAME HOTSPOT_X_DP HOTSPOT_Y_DP FRAME_DURATION_MS
    vector WIDTH_DP HEIGHT_DP VIEWPORT_WIDTH VIEWPORT_HEIGHT    (one per frame)
    path AARRGGBB nonZero|evenOdd PATH_DATA                    (one per path)

Usage: cursor-spec.py FRAMEWORKS_BASE_DIR > cursors.txt
"""

import os
import sys
import xml.etree.ElementTree as ET

A = "{http://schemas.android.com/apk/res/android}"

# Touch spots and the stylus handwriting pointer are not mouse cursors.
SKIPPED = {"SpotHover", "SpotTouch", "SpotAnchor", "Handwriting"}

FILL_STYLE = "PointerIconVectorStyleFillBlack"
STROKE_STYLE = "PointerIconVectorStyleStrokeWhite"


def parse_color(value):
    """Android colour literal -> AARRGGBB."""
    digits = value[1:]
    if len(digits) in (3, 4):
        digits = "".join(c * 2 for c in digits)
    if len(digits) == 6:
        digits = "ff" + digits
    if len(digits) != 8:
        raise ValueError(f"bad colour {value}")
    return digits.upper()


def parse_dp(value):
    if not value.endswith("dp"):
        raise ValueError(f"expected a dp dimension, got {value}")
    return value[:-2]


def main():
    base = sys.argv[1]
    res = os.path.join(base, "core/res/res")
    values = os.path.join(res, "values")

    colors = {c.get("name"): c.text.strip()
              for c in ET.parse(os.path.join(values, "colors.xml")).getroot()
              if c.tag == "color"}
    styles = {s.get("name"): {i.get("name"): i.text.strip() for i in s}
              for s in ET.parse(os.path.join(values, "styles.xml")).getroot()
              if s.tag == "style"}
    attrs = {**styles[FILL_STYLE], **styles[STROKE_STYLE]}

    def resolve_color(value):
        if value.startswith("?attr/"):
            value = attrs[value[len("?attr/"):]]
        if value.startswith("@color/"):
            value = colors[value[len("@color/"):]]
        return parse_color(value)

    def drawable(ref):
        assert ref.startswith("@drawable/"), ref
        return ET.parse(os.path.join(res, "drawable", ref[len("@drawable/"):] + ".xml")).getroot()

    def print_vector(vector):
        print("vector", parse_dp(vector.get(A + "width")), parse_dp(vector.get(A + "height")),
              vector.get(A + "viewportWidth"), vector.get(A + "viewportHeight"))
        # Paths are drawn in document order. The groups in these icons
        # have no transforms, so only their paths matter.
        for path in vector.iter("path"):
            unsupported = set(path.attrib) - {A + "pathData", A + "fillColor", A + "fillType"}
            if unsupported:
                sys.exit(f"unsupported path attributes {sorted(unsupported)}")
            color = resolve_color(path.get(A + "fillColor", "#00000000"))
            print("path", color, path.get(A + "fillType", "nonZero"),
                  " ".join(path.get(A + "pathData").split()))
        for group in vector.iter("group"):
            if group.attrib:
                sys.exit(f"unsupported group attributes {sorted(group.attrib)}")

    for attr, ref in styles["VectorPointer"].items():
        name = attr[len("pointerIcon"):]
        if name in SKIPPED:
            continue
        icon = drawable(ref)
        bitmap = drawable(icon.get(A + "bitmap"))
        if bitmap.tag == "animation-list":
            # PointerIcon uses the first frame's duration for every frame.
            frames = [drawable(item.get(A + "drawable")) for item in bitmap]
            duration = bitmap[0].get(A + "duration")
        else:
            frames = [bitmap]
            duration = "0"
        print("cursor", name, parse_dp(icon.get(A + "hotSpotX")),
              parse_dp(icon.get(A + "hotSpotY")), duration)
        for frame in frames:
            assert frame.tag == "vector", frame.tag
            print_vector(frame)


if __name__ == "__main__":
    main()
