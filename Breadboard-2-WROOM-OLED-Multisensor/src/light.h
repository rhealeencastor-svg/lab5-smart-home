#pragma once
#include <math.h>
#include <stdbool.h>

enum { LIGHT_MISSING = -1, LIGHT_OVER_RANGE = -2, FULL_SCALE_LUX = 2048 };

// TSL2561 T/FN/CL at 402 ms. The coefficients use 16x gain.
static inline int light_lux(int broadband, int infrared, bool high_gain)
{
    if (broadband < 0 || infrared < 0) return LIGHT_MISSING;
    if (broadband >= 65000 || infrared >= 65000) return LIGHT_OVER_RANGE;
    if (broadband == 0) return 0;

    float ratio = (float)infrared / broadband;
    float lux = 0;
    if (ratio <= .5f) lux = .0304f*broadband - .062f*broadband*powf(ratio,1.4f);
    else if (ratio <= .61f) lux = .0224f*broadband - .031f*infrared;
    else if (ratio <= .8f) lux = .0128f*broadband - .0153f*infrared;
    else if (ratio <= 1.3f) lux = .00146f*broadband - .00112f*infrared;
    return lroundf(fmaxf(0, lux) * (high_gain ? 1 : 16));
}

// Preserve error codes so a missing reading never looks like darkness.
static inline int light_percent(int lux)
{
    if (lux < 0) return lux;
    if (lux >= FULL_SCALE_LUX) return 100;
    return lux * 100 / FULL_SCALE_LUX;
}
