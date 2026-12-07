// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stddef.h>
#include "xsdk/texture.h"
namespace DX9 {
// PSP linear framebuffer formats (GE_FORMAT_565/5551/4444/8888).
// Source is PSP little-endian bytes. Stride and capacity are explicit.
bool ConvertPSPPixels(const void *src,size_t bytes,uint32_t stride,uint32_t width,uint32_t height,uint32_t format,uint32_t *dst,size_t pixels);
class NativeTexture {
public:
    NativeTexture()=default;
    NativeTexture(const NativeTexture&)=delete;
    NativeTexture& operator=(const NativeTexture&)=delete;
    bool uploadPSP(const void *src,size_t bytes,uint32_t stride,uint32_t w,uint32_t h,uint32_t format);
    bool bind(uint32_t slot,bool linear,bool clampU,bool clampV) const;
    bool destroy(uint32_t timeout=1000);
private:
    XsdkTexture texture_{};
};
}
