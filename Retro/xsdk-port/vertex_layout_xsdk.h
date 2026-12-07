// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "GPU/Common/VertexDecoderCommon.h"
#include "xsdk/shader.h"
namespace DX9 {
// Layout for the old Xbox DX9 decoder's native big-endian data.
// Caller allocates seven elements. Returns zero on an invalid layout.
unsigned NativeDecodedLayout(const DecVtxFormat &fmt,XsdkVertexElement (&out)[7]);
}
