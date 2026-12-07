// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "shader_xsdk.h"
#include "draw_xsdk.h"
#include "state_xsdk.h"
#include "vertex_layout_xsdk.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace DX9 {
struct NativeUniform {
    bool pixel;
    const char *name;
    const float *registerData;
    uint32_t registers;
};
// Render-thread bridge. The caller supplies decoded vertices and uniforms
// using the PSP backend's real vertex layout and register packing.
class NativeRenderBridge {
public:
    bool draw(int prim,uint32_t vertType,bool hwTransform,
        const XsdkVertexElement *layout,uint32_t layoutCount,const uint32_t *strides,
        const void *verts,uint32_t vertexCount,const uint16_t *indices,uint32_t indexCount,
        uint32_t targetWidth,uint32_t targetHeight,float rx,float ry,float rw,float rh,
        uint32_t logicalWidth,uint32_t logicalHeight,
        const NativeUniform *uniforms,uint32_t uniformCount,std::string &error);
    bool drawDecoded(int prim,uint32_t vertType,const DecVtxFormat &fmt,
        const void *verts,uint32_t vertexCount,const uint16_t *indices,uint32_t indexCount,
        uint32_t targetWidth,uint32_t targetHeight,float rx,float ry,float rw,float rh,
        uint32_t logicalWidth,uint32_t logicalHeight,
        const NativeUniform *uniforms,uint32_t uniformCount,std::string &error);
    bool clear(uint32_t timeout=1000);
private:
    struct Entry {
        std::unique_ptr<NativeShaderPair> pair;
        std::string failure;
    };
    std::map<std::vector<uint32_t>,Entry> cache_;
    NativeDrawStream stream_;
};
}
