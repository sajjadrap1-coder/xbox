// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "xsdk/shader.h"
#include "xsdk/xsc.h"
#include <string>
#include "spirv_uniforms.h"
namespace DX9 {
// One shader pair per generated GE variant and decoded vertex layout.
// The containers remain alive until both native GPU shaders are freed.
class NativeShaderPair {
public:
    NativeShaderPair()=default;
    NativeShaderPair(const NativeShaderPair&)=delete;
    NativeShaderPair& operator=(const NativeShaderPair&)=delete;
    bool build(const char *vs,const char *ps,const XsdkVertexElement *layout,uint32_t count,const uint32_t *strides,std::string &error);
    bool bind() const;
    // Values must already be packed in HLSL register order (4 floats/register).
    bool uniform(bool pixel,const char *name,const float *values,uint32_t registers) const;
    bool uniformBlocks(bool pixel,const std::map<std::string,std::vector<float>>& values,std::string& error) const;
    bool destroy(uint32_t timeout=1000);
private:
    std::vector<UniformBlock> vb_,pb_;
    XsdkXscShader vc_{},pc_{};
    XsdkShader vs_{},ps_{};
    bool ready_=false;
    bool vcOwned_=false,pcOwned_=false;
};
}
