# Googlebook OS cursors for Linux

An Xcursor theme with the mouse pointers from Googlebook OS (Android 17),
rendered the way Android draws them.

Android draws its mouse pointers at runtime from VectorDrawable XML
resources in `frameworks/base/core/res/res/drawable/pointer_*_vector.xml`.
This project reads the same resources and hotspots, with the pointer table
from the `VectorPointer` style in `styles.xml`. It parses the paths with
hwui's own `PathParser` and `VectorDrawableUtils`, and draws them with
Android's Skia, built on Linux against a few stand-in headers in `shim/`.
The steps follow `PointerIcon`, `VectorDrawable` (`Tree::drawStaging`) and
`SpriteIcon::draw()`, including the Material drop shadow Android adds to
vector pointers.

## Build and install

    make              # builds build/GoogleOS
    make install      # copies it to ~/.icons/GoogleOS

Then choose "GoogleOS" as the cursor theme, or set `XCURSOR_THEME=GoogleOS`.

You need a C++20 compiler, GNU make and Python 3. Nothing else.

## Sizes

The pointers are 24dp. Each cursor holds one image per Android display
density in `DENSITIES` (default `1 1.25 1.5 2 2.5 3 4`, which gives 24, 30,
36, 48, 60, 72 and 96 px). libXcursor picks the image closest to
`XCURSOR_SIZE`. Change the set with, for example:

    make DENSITIES="1 1.5 2 3"

The wait cursor is Android's 88-frame spinner at 16 ms per frame.

## Colours

The theme uses Android's default pointer style: black fill, white outline.
The hand, grab and drag cursors are white with a black outline, as on
Android, and the wait spinner is white dots.

## Cursor names

`scripts/make-theme.py` links the CSS and X11 cursor names Linux toolkits
ask for (`default`, `left_ptr`, `text`, `pointer`, `ew-resize`, …) to the
matching Android pointer. Android has no one-sided resize cursors, so the
edge and corner names use the double arrows. Touch spots and the stylus
handwriting pointer are left out.

## Preview

    python3 scripts/preview.py build/GoogleOS preview.png --zoom 4 --hotspots

## Sources

- `vendor/aosp/frameworks/base`: pointer resources and the hwui, input and
  view code they are drawn with, from AOSP `platform/frameworks/base`
  branch `android17-qpr2-release`, commit 008444ab4b0b (Apache 2.0).
- `vendor/skia`: the subset of Skia this renderer links, from AOSP
  `platform/external/skia` branch `android17-qpr2-release`, commit
  20843427db25 (BSD licence, in `vendor/skia/LICENSE`).
