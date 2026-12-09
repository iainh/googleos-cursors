/*
 * Renders Googlebook OS (Android 17) pointer icons into Xcursor files.
 *
 * Each step follows the Android code that draws the mouse pointer, using
 * Android's own Skia and hwui path parser:
 *
 *   - PointerIcon.getBitmapDrawableFromVectorDrawable() draws the
 *     VectorDrawable into a bitmap of its intrinsic size.
 *   - VectorDrawable draws through Tree::drawStaging(): its paths are filled
 *     into a cache bitmap scaled from the viewport, which is then drawn onto
 *     the target with bilinear filtering (libs/hwui/VectorDrawable.cpp).
 *   - SpriteIcon::draw() copies that bitmap to the pointer surface, which is
 *     the same size, with a Material drop shadow image filter
 *     (libs/input/SpriteIcon.cpp, libs/hwui/apex/android_paint.cpp).
 *
 * Usage: googleos-cursor-render OUTPUT_DIR DENSITY... < cursors.txt
 *
 * cursors.txt comes from scripts/cursor-spec.py. Each DENSITY is an Android
 * display density (dpi / 160); every cursor gets one image per density.
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkImage.h"
#include "include/core/SkPaint.h"
#include "include/core/SkPath.h"
#include "include/effects/SkImageFilters.h"

#include "PathParser.h"
#include "utils/VectorDrawableUtils.h"

using android::uirenderer::PathData;
using android::uirenderer::PathParser;
using android::uirenderer::VectorDrawableUtils;

struct VectorPath {
    SkColor fillColor;
    bool evenOdd;
    std::string pathData;
};

struct Vector {
    float widthDp, heightDp, viewportWidth, viewportHeight;
    std::vector<VectorPath> paths;
};

struct Cursor {
    std::string name;
    float hotSpotXDp, hotSpotYDp;
    int frameDurationMs;
    std::vector<Vector> frames;
};

struct Image {
    int nominalSize, width, height, hotX, hotY, delay;
    std::vector<uint32_t> pixels;  // premultiplied ARGB
};

// TypedValue.complexToDimensionPixelSize(), which VectorDrawable uses for
// android:width and android:height.
static int dimensionPixelSize(float dp, float density) {
    float f = dp * density;
    int res = (int)(f >= 0 ? f + 0.5f : f - 0.5f);
    if (res != 0) return res;
    if (dp == 0) return 0;
    return dp > 0 ? 1 : -1;
}

// Android's bitmaps are RGBA; BGRA gives the same pixels in the byte order
// Xcursor uses.
static SkBitmap newBitmap(int width, int height) {
    SkBitmap bitmap;
    bitmap.allocPixels(
            SkImageInfo::Make(width, height, kBGRA_8888_SkColorType, kPremul_SkAlphaType));
    bitmap.eraseColor(SK_ColorTRANSPARENT);
    return bitmap;
}

static void parsePath(SkPath* path, const std::string& pathData) {
    PathData data;
    PathParser::ParseResult result;
    PathParser::getPathDataFromAsciiString(&data, &result, pathData.c_str(), pathData.size());
    if (result.failureOccurred) {
        fprintf(stderr, "bad pathData: %s\n", result.failureMessage.c_str());
        exit(1);
    }
    VectorDrawableUtils::verbsToPath(path, data);
}

// Tree::updateBitmapCache() and FullPath::draw(). The pointer icons only use
// filled paths, and their groups have no transforms.
static SkBitmap drawCache(const Vector& vector, int width, int height) {
    SkBitmap cache = newBitmap(width, height);
    SkCanvas canvas(cache);
    canvas.scale(width / vector.viewportWidth, height / vector.viewportHeight);
    for (const VectorPath& vp : vector.paths) {
        if (vp.fillColor == SK_ColorTRANSPARENT) continue;
        SkPath path;
        parsePath(&path, vp.pathData);
        path.setFillType(vp.evenOdd ? SkPathFillType::kEvenOdd : SkPathFillType::kWinding);
        SkPaint paint;
        paint.setColor(vp.fillColor);
        paint.setStyle(SkPaint::kFill_Style);
        paint.setAntiAlias(true);
        canvas.drawPath(path, paint);
    }
    return cache;
}

static SkBitmap drawPointer(const Vector& vector, float density) {
    // PointerIcon.getBitmapDrawableFromVectorDrawable(), pointer scale 1.
    int width = dimensionPixelSize(vector.widthDp, density);
    int height = dimensionPixelSize(vector.heightDp, density);

    // Tree::drawStaging(): the cache is drawn with bilinear filtering.
    sk_sp<SkImage> cache = drawCache(vector, width, height).asImage();
    SkBitmap bitmap = newBitmap(width, height);
    {
        SkCanvas canvas(bitmap);
        SkPaint paint;
        canvas.drawImageRect(cache, SkRect::MakeWH(width, height), SkRect::MakeWH(width, height),
                             SkSamplingOptions(SkFilterMode::kLinear), &paint,
                             SkCanvas::kFast_SrcRectConstraint);
    }

    // SpriteIcon::draw() onto a surface the size of the icon.
    SkBitmap surface = newBitmap(width, height);
    {
        SkCanvas canvas(surface);
        SkPaint paint;
        paint.setBlendMode(SkBlendMode::kSrc);
        // AIMAGE_FILTER_DROP_SHADOW_FOR_POINTER_ICON
        sk_sp<SkImageFilter> keyShadow = SkImageFilters::DropShadow(
                0.0f, 1.0f, 2.0f, 2.0f, SkColorSetARGB(0x4D, 0x00, 0x00, 0x00), nullptr);
        sk_sp<SkImageFilter> ambientShadow = SkImageFilters::DropShadow(
                0.0f, 1.0f, 3.0f, 3.0f, SkColorSetARGB(0x26, 0x00, 0x00, 0x00), nullptr);
        paint.setImageFilter(SkImageFilters::Compose(ambientShadow, keyShadow));
        canvas.drawImage(bitmap.asImage(), 0, 0, SkSamplingOptions(), &paint);
    }
    return surface;
}

static std::vector<Cursor> readCursors(std::istream& in) {
    std::vector<Cursor> cursors;
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream words(line);
        std::string kind;
        words >> kind;
        if (kind == "cursor") {
            Cursor c;
            words >> c.name >> c.hotSpotXDp >> c.hotSpotYDp >> c.frameDurationMs;
            cursors.push_back(c);
        } else if (kind == "vector") {
            Vector v;
            words >> v.widthDp >> v.heightDp >> v.viewportWidth >> v.viewportHeight;
            cursors.back().frames.push_back(v);
        } else if (kind == "path") {
            VectorPath p;
            std::string color, fillType;
            words >> color >> fillType >> std::ws;
            std::getline(words, p.pathData);
            p.fillColor = (SkColor)strtoul(color.c_str(), nullptr, 16);
            p.evenOdd = fillType == "evenOdd";
            cursors.back().frames.back().paths.push_back(p);
        } else if (!kind.empty()) {
            fprintf(stderr, "bad input line: %s\n", line.c_str());
            exit(1);
        }
    }
    return cursors;
}

static void put32(FILE* f, uint32_t value) {
    uint8_t bytes[4] = {(uint8_t)value, (uint8_t)(value >> 8), (uint8_t)(value >> 16),
                        (uint8_t)(value >> 24)};
    fwrite(bytes, 1, 4, f);
}

static void writeXcursor(const std::string& path, const std::vector<Image>& images) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) {
        fprintf(stderr, "%s: %s\n", path.c_str(), strerror(errno));
        exit(1);
    }
    const uint32_t imageType = 0xfffd0002;
    const uint32_t fileHeader = 16, tocEntry = 12, imageHeader = 36;
    fwrite("Xcur", 1, 4, f);
    put32(f, fileHeader);
    put32(f, 0x10000);
    put32(f, images.size());
    uint32_t position = fileHeader + tocEntry * images.size();
    for (const Image& image : images) {
        put32(f, imageType);
        put32(f, image.nominalSize);
        put32(f, position);
        position += imageHeader + 4 * image.pixels.size();
    }
    for (const Image& image : images) {
        put32(f, imageHeader);
        put32(f, imageType);
        put32(f, image.nominalSize);
        put32(f, 1);
        put32(f, image.width);
        put32(f, image.height);
        put32(f, image.hotX);
        put32(f, image.hotY);
        put32(f, image.delay);
        for (uint32_t pixel : image.pixels) put32(f, pixel);
    }
    if (fclose(f) != 0) {
        fprintf(stderr, "%s: %s\n", path.c_str(), strerror(errno));
        exit(1);
    }
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s OUTPUT_DIR DENSITY... < cursors.txt\n", argv[0]);
        return 1;
    }
    std::string outputDir = argv[1];
    std::vector<float> densities;
    for (int i = 2; i < argc; i++) densities.push_back(strtof(argv[i], nullptr));

    for (const Cursor& cursor : readCursors(std::cin)) {
        std::vector<Image> images;
        for (float density : densities) {
            // PointerIcon.loadResource(): the hotspot dimensions are truncated.
            int hotX = (int)(cursor.hotSpotXDp * density);
            int hotY = (int)(cursor.hotSpotYDp * density);
            int nominalSize = dimensionPixelSize(cursor.frames[0].widthDp, density);
            for (const Vector& frame : cursor.frames) {
                SkBitmap bitmap = drawPointer(frame, density);
                Image image{nominalSize, bitmap.width(), bitmap.height(), hotX, hotY,
                            cursor.frames.size() > 1 ? cursor.frameDurationMs : 0, {}};
                for (int y = 0; y < bitmap.height(); y++) {
                    for (int x = 0; x < bitmap.width(); x++) {
                        const uint8_t* bgra = (const uint8_t*)bitmap.getAddr32(x, y);
                        image.pixels.push_back(bgra[3] << 24 | bgra[2] << 16 |
                                               bgra[1] << 8 | bgra[0]);
                    }
                }
                images.push_back(std::move(image));
            }
        }
        writeXcursor(outputDir + "/" + cursor.name, images);
    }
    return 0;
}
