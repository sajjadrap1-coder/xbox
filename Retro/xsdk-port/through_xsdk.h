// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "GPU/Common/VertexDecoderCommon.h"
#include <vector>
namespace DX9 {
// Canonical float vertex data avoids endian-dependent packed color fetches.
struct NativeSoftVertex { float position[4],uv[3],color[4],secondary[4]; };
bool BuildThroughVertices(const void *decoded,size_t decodedBytes,const DecVtxFormat &fmt,
    uint32_t vertType,uint32_t vertexCount,const uint16_t *indices,uint32_t indexCount,
    int prim,std::vector<NativeSoftVertex>& out);
}
