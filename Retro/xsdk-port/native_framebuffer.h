// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "edram_layout.h"
#include "xsdk/gpu.h"
#include "xsdk/texture.h"

namespace TarashehXSDK {
// Native replacement for the framebuffer resource/resolve part of DX9.
// All calls on render thread. A successful bind/snapshot invalidates draw state.
// No implicit eviction. Caller must allocate display target from same pool.
class Framebuffer {
public:
    Framebuffer() : slot_(-1), w_(0), h_(0), physicalW_(0), texture_{} {}
    Framebuffer(const Framebuffer&)=delete;
    Framebuffer& operator=(const Framebuffer&)=delete;
    bool create(EdramLayout &pool, uint32_t w, uint32_t h,const Framebuffer *sharedDepth=nullptr);
    bool bind(const EdramLayout &pool) const;
    bool initialize(const EdramLayout &pool, uint32_t color, float depth, uint8_t stencil);
    bool snapshot(const EdramLayout &pool);
    bool destroy(EdramLayout &pool, uint32_t timeoutMs=1000);
    const XsdkTexture *texture() const { return slot_>=0 ? &texture_ : nullptr; }
    uint32_t width() const {return w_;}
    uint32_t height() const {return h_;}
    uint32_t physicalWidth() const {return physicalW_;}
    // Crop texture U to width()/physicalWidth() at presentation.
private:
    int slot_;
    uint32_t w_,h_,physicalW_;
    bool sharedDepth_=false;
    XsdkTexture texture_;
};
}
