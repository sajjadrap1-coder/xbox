// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "texture_xsdk.h"
#include <vector>
namespace DX9 {
// Handles direct-color PSP textures only. A framebuffer manager must resolve
// and bind render-to-texture aliases separately before calling this path.
class NativeMemoryTexture {
public:
    bool prepare();
    bool destroy(uint32_t timeout=1000);
private:
    NativeTexture texture_;
    std::vector<uint8_t> previous_,linear_;
    uint32_t width_=0,height_=0,stride_=0,format_=0;
    bool swizzled_=false,fullAlpha_=false;
};
}
