// SPDX-License-Identifier: MIT
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum { OFF, ON, BLINK } output_mode_t;

typedef struct {
    output_mode_t mode;
    bool high;
    uint32_t pulses;
    int64_t last_change_ms;
} output_t;

bool output_select(output_t *out, const char *mode, int64_t now_ms);
bool output_tick(output_t *out, int64_t now_ms);
const char *output_name(const output_t *out);
