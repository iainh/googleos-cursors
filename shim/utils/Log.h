// Stand-in for Android's <utils/Log.h>.

#pragma once

#include <stdio.h>
#include <stdlib.h>

#define ALOGD(...) ((void)0)
#define LOG_ALWAYS_FATAL(...) \
    (fprintf(stderr, __VA_ARGS__), fputc('\n', stderr), abort())
