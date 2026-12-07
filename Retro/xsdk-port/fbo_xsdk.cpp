// SPDX-License-Identifier: GPL-2.0-or-later
#include "fbo_xsdk.h"
#include <new>
namespace DX9 {
struct FBO { TarashehXSDK::Framebuffer native; };
static EdramLayout pool;
static FBO display;
static FBO *active=nullptr;
static bool ready=false;
static unsigned count=0;
static uint32_t generation=0;
static XsdkSamplerState sampler;
static bool bind(FBO *f) {
    if(!f || !f->native.bind(pool))return false;
    active=f;
    ++generation; // xSDK reset state; renderer must reapply depth/blend/shaders/viewport.
    return true;
}
bool fbo_init(uint32_t w,uint32_t h) {
    if(ready)return display.native.width()==w && display.native.height()==h;
    if(!display.native.create(pool,w,h))return false;
    if(!display.native.initialize(pool,0xff000000,1.0f,0)) {
        display.native.destroy(pool);
        return false;
    }
    XsdkSampler settings={};
    settings.mag_filter=XSDK_FILTER_POINT;settings.min_filter=XSDK_FILTER_POINT;
    settings.mip_filter=XSDK_FILTER_POINT;
    settings.address_u=XSDK_ADDRESS_CLAMP;settings.address_v=XSDK_ADDRESS_CLAMP;
    xsdk_texture_sampler_state(&sampler,&settings);
    ready=bind(&display);
    return ready;
}
bool fbo_shutdown() {
    if(!ready)return true;
    if(count!=0)return false; // caller must release all offscreen targets first.
    if(!display.native.destroy(pool))return false;
    active=nullptr;ready=false;++generation;return true;
}
FBO *fbo_create(int w,int h,int colors,bool z_stencil,FBOColorDepth depth,FBO *sharedDepth) {
    if(!ready||w<=0||h<=0||colors!=1)return nullptr;
    // The old Xbox branch always allocated 32-bit color + depth. Preserve that
    // storage here. PSP-specific 16-bit quantization belongs in the shader path.
    (void)z_stencil;(void)depth;
    FBO *f=new(std::nothrow) FBO;
    if(!f)return nullptr;
    if(!f->native.create(pool,uint32_t(w),uint32_t(h),sharedDepth?&sharedDepth->native:nullptr)) {delete f;return nullptr;}
    FBO *prior=active;
    if(!f->native.initialize(pool,0,1.0f,0)) {
        if(f->native.destroy(pool))delete f;
        if(prior)bind(prior);
        return nullptr;
    }
    ++count;
    if(prior)bind(prior);else bind(&display);
    return f;
}
bool fbo_resolve(FBO *f) {
    if(!ready||!f)return false;
    FBO *prior=active;
    if(!f->native.snapshot(pool))return false;
    ++generation;
    return bind(prior?prior:&display);
}
bool fbo_bind_as_render_target(FBO *f) {
    if(!ready||!f)return false;
    if(active==f)return true;
    // Persist the outgoing target without clearing the eDRAM region.
    if(active && !active->native.snapshot(pool))return false;
    return bind(f);
}
bool fbo_unbind(){return ready&&fbo_bind_as_render_target(&display);}
bool fbo_present_to(uint32_t address){
    if(!address||!fbo_unbind())return false;
    xsdk_gpu_set_depth_clear(1.0f,0);
    xsdk_gpu_set_resolve_clears(true,true);
    xsdk_gpu_resolve(address,display.native.physicalWidth(),display.native.height(),0xff000000);
    active=nullptr;++generation;
    return true;
}
const XsdkTexture *fbo_get_color_texture(FBO *f) {
    if(!f||!fbo_resolve(f))return nullptr;
    return f->native.texture();
}
const XsdkTexture *fbo_get_rtt(FBO *f){return fbo_get_color_texture(f);}
bool fbo_bind_color_as_texture(FBO *f,int color) {
    if(color!=0)return false;
    const XsdkTexture *t=fbo_get_color_texture(f);
    if(!t)return false;
    xsdk_gpu_set_texture(0,t,&sampler);
    return true;
}
bool fbo_bind_for_read(FBO *f){return fbo_resolve(f);}
bool fbo_destroy(FBO *f) {
    if(!f || f==&display || !ready)return false;
    if(active==f && !fbo_unbind())return false;
    if(!f->native.destroy(pool))return false;
    delete f;--count;return true;
}
void fbo_get_dimensions(FBO *f,int *w,int *h) {
    if(w)*w=f?int(f->native.width()):0;
    if(h)*h=f?int(f->native.height()):0;
}
float fbo_texture_u_scale(FBO *f) {
    return f?float(f->native.width())/float(f->native.physicalWidth()):0.0f;
}
uint32_t fbo_state_generation(){return generation;}
bool fbo_active_size(uint32_t &w,uint32_t &h){
    if(!ready||!active)return false;
    w=active->native.width();h=active->native.height();return w&&h;
}
}
