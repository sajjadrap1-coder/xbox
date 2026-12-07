// SPDX-License-Identifier: GPL-2.0-or-later
#include "native_framebuffer.h"
namespace TarashehXSDK {
bool Framebuffer::create(EdramLayout &pool,uint32_t w,uint32_t h,const Framebuffer *sharedDepth) {
    if(slot_>=0 || !w || !h || w>1280 || h>720) return false;
    const uint32_t pw=(w+31u)&~31u;
    if(sharedDepth&&(sharedDepth->physicalW_!=pw||sharedDepth->h_!=h))return false;
    int id=pool.acquire(xsdk_gpu_target_tiles(pw,h),sharedDepth?sharedDepth->slot_:-1);
    if(id<0)return false;
    if(!NT_SUCCESS(xsdk_texture_create(&texture_,XSDK_FORMAT_A8R8G8B8,pw,h,1,true))) {
        pool.release(id);
        return false;
    }
    xsdk_texture_base_at_corner(&texture_);
    slot_=id; w_=w; h_=h; physicalW_=pw;sharedDepth_=sharedDepth!=nullptr;
    return true;
}
bool Framebuffer::bind(const EdramLayout &pool) const {
    const EdramLayout::Slot *s=pool.get(slot_);
    if(!s)return false;
    xsdk_gpu_set_target_at(physicalW_,h_,s->color,s->depth);
    xsdk_gpu_set_viewport(0,0,float(w_),float(h_),0,1);
    xsdk_gpu_set_scissor(0,0,w_,h_);
    return true;
}
bool Framebuffer::initialize(const EdramLayout &pool,uint32_t color,float depth,uint8_t stencil) {
    if(!bind(pool))return false;
    xsdk_gpu_set_depth_clear(depth,stencil);
    xsdk_gpu_set_resolve_clears(true,!sharedDepth_);
    // First resolve clears the newly reserved eDRAM region.
    xsdk_gpu_resolve_texture(&texture_,color);
    // Second resolve captures that initialized color without clearing depth.
    return snapshot(pool);
}
bool Framebuffer::snapshot(const EdramLayout &pool) {
    if(!bind(pool))return false;
    xsdk_gpu_set_resolve_clears(false,false);
    xsdk_gpu_resolve_texture(&texture_,0);
    xsdk_gpu_set_resolve_clears(true,true);
    return true;
}
bool Framebuffer::destroy(EdramLayout &pool,uint32_t timeoutMs) {
    if(slot_<0)return true;
    if(!pool.get(slot_))return false;
    if(!NT_SUCCESS(xsdk_gpu_wait(xsdk_gpu_fence(),timeoutMs)))return false;
    xsdk_texture_free(&texture_);
    pool.release(slot_);
    slot_=-1;w_=h_=physicalW_=0;sharedDepth_=false;texture_=XsdkTexture{};
    return true;
}
}
