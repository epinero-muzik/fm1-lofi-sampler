/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "fm_patch.h"
/* CHOPBOX OS: a sampler, so the built-in DX7 voice bank (about 10 KB of flash, 16 KB of RAM) is not carried: the build's heap for the Bluetooth/USB tasks is what the statics leave. Every program reads as a blank patch. */

static const uint8_t factory_blank[128];
FM1_DSP_CODE const uint8_t *groove_fm_factory_raw(unsigned program)
{
    (void)program;
    return factory_blank;
}
FM1_DSP_CODE void groove_fm_factory(uint8_t p[156], unsigned program)
{
    groove_fm_unpack(p,groove_fm_factory_raw(program));
}
