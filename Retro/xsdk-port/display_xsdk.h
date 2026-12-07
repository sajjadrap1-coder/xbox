// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "shader_xsdk.h"
#include "draw_xsdk.h"
#include "texture_xsdk.h"
#include "fbo_xsdk.h"
namespace DX9 {
class NativeDisplay {
public:
    bool copy(FBO *source,uint32_t address,uint32_t stride,uint32_t format,std::string &error);
    bool destroy(uint32_t timeout=1000);
private:
    NativeShaderPair shader_;
    NativeDrawStream stream_;
    NativeTexture pixels_;
    bool ready_=false;
};
}
