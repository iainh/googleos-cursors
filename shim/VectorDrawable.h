// Stand-in for frameworks/base/libs/hwui/VectorDrawable.h. PathParser and
// VectorDrawableUtils only need VectorDrawable::Path::Data, copied here
// unchanged, and the PathData name for it.

#pragma once

#include <stddef.h>

#include <vector>

#include <SkPath.h>

namespace android {
namespace uirenderer {
namespace VectorDrawable {

class Path {
public:
    struct Data {
        std::vector<char> verbs;
        std::vector<size_t> verbSizes;
        std::vector<float> points;
        bool operator==(const Data& data) const {
            return verbs == data.verbs && verbSizes == data.verbSizes && points == data.points;
        }
    };
};

}  // namespace VectorDrawable

typedef VectorDrawable::Path::Data PathData;

}  // namespace uirenderer
}  // namespace android
