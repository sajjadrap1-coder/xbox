// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "xsdk/gpu.h"
namespace DX9 {
// Three bounded upload arenas, with a fence before CPU reuses GPU-read pages.
// Caller must bind native shaders, textures and GE state before submit.
class NativeDrawStream {
public:
    NativeDrawStream()=default;
    NativeDrawStream(const NativeDrawStream&)=delete;
    NativeDrawStream& operator=(const NativeDrawStream&)=delete;
    bool submit(int gePrimitive,const void *vertices,uint32_t vertexCount,uint32_t stride,
                const uint16_t *indices,uint32_t indexCount);
    bool destroy(uint32_t timeout=1000);
private:
    enum { Pages=3, Bytes=2*1024*1024 };
    struct Page { volatile uint32_t *mem=nullptr; uint32_t used=0,fence=0; bool pending=false; };
    Page pages_[Pages];
    unsigned current_=0;
    bool reserve(uint32_t bytes,Page *&page,uint32_t &offset);
};
}
