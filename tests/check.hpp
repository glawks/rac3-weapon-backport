// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdio>

inline int g_failures = 0;

#define CHECK(condition)                                                              \
    do {                                                                              \
        if (!(condition)) {                                                           \
            std::printf("%s:%d: failed: %s\n", __FILE__, __LINE__, #condition);       \
            ++g_failures;                                                             \
        }                                                                             \
    } while (false)

inline int report() {
    std::printf(g_failures == 0 ? "all passed\n" : "%d failed\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
