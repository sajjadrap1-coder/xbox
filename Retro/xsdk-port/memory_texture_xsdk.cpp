// SPDX-License-Identifier: GPL-2.0-or-later
#include "memory_texture_xsdk.h"
#include "GPU/GPUState.h"
#include "Core/MemMap.h"
#include <cstring>
#include <algorithm>
namespace DX9 {
static bool safeRAM(uint32_t address,size_t bytes){
    // Restrict to actual RAM, not mirrored VRAM (may contain rendered GPU data).
    uint32_t a=address&0x3fffffff;
    return a>=0x08000000 && a-0x08000000<Memory::g_MemorySize &&
        bytes<=Memory::g_MemorySize-(a-0x08000000) &&
        Memory::IsValidAddress(address) && Memory::IsValidAddress(address+uint32_t(bytes-1));
}
bool NativeMemoryTexture::prepare(){
    if(!gstate.isTextureMapEnabled()||gstate.isModeClear())return true;
    const uint32_t fmt=gstate.getTextureFormat();
    const uint32_t w=gstate.getTextureWidth(0),h=gstate.getTextureHeight(0);
    const uint32_t addr=gstate.getTextureAddress(0),stride=gstate.texbufwidth[0]&0x7ff;
    const bool swizzle=gstate.isTextureSwizzled();
    // Reject CLUT/DXT/mipmaps until their dedicated decoders are ported.
    if(fmt>3||!w||!h||w>512||h>512||stride<w||stride>2048||((gstate.texmode>>16)&7))return false;
    const uint32_t bpp=fmt==3?4:2,row=stride*bpp;
    const uint32_t tiles=(row+15)/16;
    if(swizzle&&row>=16&&row%16)return false;
    const size_t bytes=swizzle?size_t(tiles)*((h+7)/8)*128:size_t(row)*h;
    if(!bytes||!safeRAM(addr,bytes))return false;
    const uint8_t *src=Memory::GetPointer(addr);
    if(!src)return false;
    const bool same=width_==w&&height_==h&&stride_==stride&&format_==fmt&&swizzled_==swizzle&&
        previous_.size()==bytes&&std::memcmp(src,previous_.data(),bytes)==0;
    if(!same){
        // Snapshot PSP memory before decode, to avoid mismatching cached bytes.
        std::vector<uint8_t> raw(src,src+bytes);
        const uint8_t *pixels=raw.data();
        if(swizzle){
            linear_.resize(size_t(row)*h);
            for(uint32_t y=0;y<h;y++)for(uint32_t x=0;x<row;x+=16){
                const size_t block=(size_t(y/8)*tiles+x/16)*128+(y%8)*16;
                std::memcpy(linear_.data()+size_t(y)*row+x,raw.data()+block,std::min(16u,row-x));
            }
            pixels=linear_.data();
        }
        bool opaque=true;
        for(uint32_t y=0;y<h&&opaque;y++)for(uint32_t x=0;x<w&&opaque;x++){
            const uint8_t *p=pixels+size_t(y)*row+x*bpp;
            if(fmt==1)opaque=(p[1]&0x80)!=0;
            else if(fmt==2)opaque=(p[1]&0xf0)==0xf0;
            else if(fmt==3)opaque=p[3]==255;
        }
        if(!texture_.uploadPSP(pixels,size_t(row)*h,stride,w,h,fmt))return false;
        previous_.swap(raw);width_=w;height_=h;stride_=stride;format_=fmt;swizzled_=swizzle;fullAlpha_=opaque;
    }
    const bool linear=(gstate.texfilter&1)||((gstate.texfilter>>8)&1);
    if(!texture_.bind(0,linear,gstate.isTexCoordClampedS(),gstate.isTexCoordClampedT()))return false;
    gstate_c.curTextureWidth=w;gstate_c.curTextureHeight=h;
    gstate_c.flipTexture=false;gstate_c.textureFullAlpha=fullAlpha_;
    return true;
}
bool NativeMemoryTexture::destroy(uint32_t timeout){
    if(!texture_.destroy(timeout))return false;
    previous_.clear();linear_.clear();width_=height_=stride_=format_=0;swizzled_=fullAlpha_=false;return true;
}
}
