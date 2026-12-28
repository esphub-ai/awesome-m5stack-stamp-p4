// SPDX-License-Identifier: MIT
#include "output.h"
#include <string.h>

static const char *const names[] = {"off", "on", "blink"};

const char *output_name(const output_t *out)
{
    return names[out->mode];
}

static void drive(output_t *out, bool high, int64_t now_ms)
{
    if (high && !out->high) ++out->pulses;
    out->high = high;
    out->last_change_ms = now_ms;
}

bool output_select(output_t *out, const char *mode, int64_t now_ms)
{
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        if (strcmp(mode, names[i]) != 0) continue;
        if (out->mode != i) {
            out->mode = (output_mode_t)i;
            drive(out, i != OFF, now_ms);
        }
        return true;
    }
    return false;
}

bool output_tick(output_t *out, int64_t now_ms)
{
    if (out->mode != BLINK || now_ms - out->last_change_ms < 500) return false;
    drive(out, !out->high, now_ms);
    return true;
}
