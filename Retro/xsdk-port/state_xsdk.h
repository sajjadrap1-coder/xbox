// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stdint.h>
struct GPUgstate;
namespace DX9 {
// Apply PSP GE draw state after binding a native target. Returns false for
// unsupported blend equations/factors or an empty/invalid draw rectangle.
bool ApplyNativeDrawState(int prim, uint32_t targetWidth, uint32_t targetHeight,
    float renderX, float renderY, float renderWidth, float renderHeight,
    uint32_t logicalWidth, uint32_t logicalHeight);
}
