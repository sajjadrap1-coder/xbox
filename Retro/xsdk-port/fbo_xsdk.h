// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "native_framebuffer.h"

// Native branch of PPSSPP's GPU/Directx9/helper/fbo.h.
// Deliberately exposes XsdkTexture, never a fake IDirect3DTexture9.
namespace DX9 {
struct FBO;
enum FBOColorDepth { FBO_8888, FBO_565, FBO_4444, FBO_5551 };
bool fbo_init(uint32_t outputWidth=1280, uint32_t outputHeight=720);
bool fbo_shutdown();
FBO *fbo_create(int width,int height,int num_color_textures,bool z_stencil,FBOColorDepth depth=FBO_8888,FBO *sharedDepth=nullptr);
bool fbo_bind_as_render_target(FBO *fbo);
bool fbo_bind_color_as_texture(FBO *fbo,int color);
bool fbo_bind_for_read(FBO *fbo);
bool fbo_unbind();
// Resolve the display target into a front buffer reserved by xsdk_present_begin.
bool fbo_present_to(uint32_t address);
bool fbo_destroy(FBO *fbo);
void fbo_get_dimensions(FBO *fbo,int *w,int *h);
bool fbo_resolve(FBO *fbo);
const XsdkTexture *fbo_get_color_texture(FBO *fbo);
const XsdkTexture *fbo_get_rtt(FBO *fbo);
float fbo_texture_u_scale(FBO *fbo);
uint32_t fbo_state_generation();
bool fbo_active_size(uint32_t &width,uint32_t &height);
}
