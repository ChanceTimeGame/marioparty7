#include "dolphin.h"

/* Unreferenced easing helper: ((b - a) / (c - a)) clamped to 1, squared. Own file, it keeps its own 1.0f. */
f32 EaseSquare(f32 a, f32 b, f32 c)
{
    f32 t = (b - a) / (c - a);

    if (t > 1.0f) {
        t = 1.0f;
    }
    return t * t;
}
