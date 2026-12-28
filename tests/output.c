// SPDX-License-Identifier: MIT
#include "output.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    output_t out = {0};
    assert(!strcmp(output_name(&out), "off") && !out.high && out.pulses == 0);
    assert(!output_tick(&out, 10000));
    assert(output_select(&out, "on", 11000));
    assert(out.high && out.pulses == 1);
    assert(!output_tick(&out, 12000));
    assert(output_select(&out, "blink", 12000));
    assert(out.high && out.pulses == 1);
    assert(!output_tick(&out, 12499));
    assert(output_tick(&out, 12500) && !out.high);
    assert(output_select(&out, "blink", 12700));
    assert(!output_select(&out, "invalid", 12800));
    assert(!strcmp(output_name(&out), "blink") && !out.high);
    assert(output_tick(&out, 13000) && out.high && out.pulses == 2);
    assert(output_select(&out, "off", 13001));
    assert(!output_tick(&out, 15000) && !out.high && out.pulses == 2);
    assert(output_select(&out, "blink", 15001) && out.high && out.pulses == 3);
    return 0;
}
