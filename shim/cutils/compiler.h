// Stand-in for Android's <cutils/compiler.h>.

#pragma once

#define CC_LIKELY(exp) (__builtin_expect(!!(exp), true))
#define CC_UNLIKELY(exp) (__builtin_expect(!!(exp), false))
