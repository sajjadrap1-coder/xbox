// SPDX-License-Identifier: GPL-2.0-or-later
#include "native_targets.h"
#include "GPU/GPUState.h"
#include "Core/MemMap.h"
#include <algorithm>
namespace DX9 {
static uint32_t vramOffset(uint32_t address){return address&0x1fffff;}
static bool isVRAM(uint32_t address){return (address&0x3f800000)==0x04000000;}
static uint32_t pixelBytes(uint32_t fmt){return fmt==3?4:2;}
static bool intersects(uint32_t a,uint32_t as,uint32_t b,uint32_t bs){
    return uint64_t(a)<uint64_t(b)+bs&&uint64_t(b)<uint64_t(a)+as;
}
bool NativeTargets::prepare(uint32_t &tw,uint32_t &th,float &rx,float &ry,float &rw,float &rh,uint32_t &lw,uint32_t &lh){
    const uint32_t addr=vramOffset(gstate.getFrameBufAddress()),depth=vramOffset(gstate.getDepthBufAddress());
    const uint32_t stride=gstate.FrameBufStride(),zs=gstate.DepthBufStride(),fmt=gstate.FrameBufFormat();
    const uint32_t regionW=gstate.getRegionX2()+1,regionH=gstate.getRegionY2()+1;
    const uint32_t w=std::min(stride,regionW>1?regionW:480u);
    const uint32_t h=regionH>1?regionH:272;
    if(!stride||!w||!h||w>512||h>512||fmt>3||
       uint64_t(addr)+uint64_t(stride)*h*pixelBytes(fmt)>Memory::VRAM_SIZE)return false;
    Target *target=nullptr;
    FBO *sharedDepth=nullptr;
    for(auto &t:targets_){
        if(t.address==addr&&t.stride==stride&&t.format==fmt&&t.depth==depth&&t.depthStride==zs&&t.w==w&&t.h==h){target=&t;break;}
        if(intersects(addr,stride*h*pixelBytes(fmt),t.address,t.stride*t.h*pixelBytes(t.format)))return false;
        // Share only the same depth address, stride and surface geometry.
        if(zs&&t.depthStride&&intersects(depth,zs*h*2,t.depth,t.depthStride*t.h*2)){
            if(depth!=t.depth||zs!=t.depthStride||w!=t.w||h!=t.h)return false;
            sharedDepth=t.fbo;
        }
    }
    if(!target){
        if(targets_.size()>=8)return false;
        static const FBOColorDepth formats[]={FBO_565,FBO_5551,FBO_4444,FBO_8888};
        FBO *f=fbo_create(w,h,1,true,formats[fmt],sharedDepth);
        if(!f)return false;
        targets_.push_back({addr,depth,stride,zs,fmt,w,h,f});
        target=&targets_.back();
    }
    if(!fbo_bind_as_render_target(target->fbo)||!fbo_active_size(tw,th))return false;
    lw=w;lh=h;rx=ry=0;rw=tw;rh=th;
    gstate_c.curRTWidth=w;gstate_c.curRTHeight=h;
    if(gstate.isTextureMapEnabled()&&!gstate.isModeClear()){
        uint32_t ta=gstate.getTextureAddress(0);
        if(isVRAM(ta)){
            const uint32_t off=vramOffset(ta);
            const uint32_t tf=gstate.getTextureFormat();
            Target *sample=nullptr;
            for(auto &t:targets_)if(t.address==off&&t.format==tf){sample=&t;break;}
            // Exact matching aliases only. Reject padded/cropped and format-reinterpreted
            // aliases until their UV correction and conversion are implemented.
            if(!sample||fbo_texture_u_scale(sample->fbo)!=1.0f||
               sample->w!=uint32_t(gstate.getTextureWidth(0))||
               sample->h!=uint32_t(gstate.getTextureHeight(0)))return false;
            if(!fbo_bind_color_as_texture(sample->fbo,0))return false;
            gstate_c.curTextureWidth=sample->w;gstate_c.curTextureHeight=sample->h;
            gstate_c.textureFullAlpha=false;gstate_c.flipTexture=false;
        }else if(!ram_.prepare())return false;
    }
    return true;
}
FBO *NativeTargets::findDisplay(uint32_t address,uint32_t stride,uint32_t format)const{
    if(!isVRAM(address))return nullptr;
    for(const auto &t:targets_)if(t.address==vramOffset(address)&&t.stride==stride&&t.format==format)return t.fbo;
    return nullptr;
}
bool NativeTargets::destroy(uint32_t timeout){
    if(!ram_.destroy(timeout))return false;
    while(!targets_.empty()){
        if(!fbo_destroy(targets_.back().fbo))return false;
        targets_.pop_back();
    }
    return true;
}
}
