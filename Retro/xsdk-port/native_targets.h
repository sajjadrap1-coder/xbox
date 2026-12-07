// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "fbo_xsdk.h"
#include "memory_texture_xsdk.h"
#include <vector>
namespace DX9 {
// Native render targets keyed by PSP VRAM address. No silent eviction: until
// VRAM writeback exists, an exhausted pool or alias must fail explicitly.
class NativeTargets {
public:
    bool prepare(uint32_t &tw,uint32_t &th,float &rx,float &ry,float &rw,float &rh,uint32_t &lw,uint32_t &lh);
    FBO *findDisplay(uint32_t address,uint32_t stride,uint32_t format) const;
    bool destroy(uint32_t timeout=1000);
private:
    struct Target { uint32_t address,depth,stride,depthStride,format,w,h; FBO *fbo; };
    std::vector<Target> targets_;
    NativeMemoryTexture ram_;
};
}
