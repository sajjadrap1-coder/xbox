// SPDX-License-Identifier: GPL-2.0-or-later
#include "texture_xsdk.h"
#include "xsdk/gpu.h"
#include <vector>
namespace DX9 {
static uint32_t expand(uint32_t v,unsigned bits){return bits==4?(v<<4)|v:bits==5?(v<<3)|(v>>2):(v<<2)|(v>>4);}
bool ConvertPSPPixels(const void *source,size_t bytes,uint32_t stride,uint32_t w,uint32_t h,uint32_t fmt,uint32_t *dst,size_t pixels){
    if(!source||!dst||!w||!h||w>2048||h>2048||stride<w||fmt>3||size_t(w)*h>pixels)return false;
    const unsigned bpp=fmt==3?4:2;
    if(uint64_t(stride)*(h-1)*bpp+uint64_t(w)*bpp>bytes)return false;
    const uint8_t *src=static_cast<const uint8_t*>(source);
    for(uint32_t y=0;y<h;y++){
        const uint8_t *row=src+size_t(y)*stride*bpp;
        for(uint32_t x=0;x<w;x++){
            const uint8_t *p=row+x*bpp;
            uint32_t r,g,b,a=255;
            if(fmt==3){r=p[0];g=p[1];b=p[2];a=p[3];}
            else {
                const uint32_t v=p[0]|uint32_t(p[1])<<8;
                if(fmt==0){r=expand(v&31,5);g=expand(v>>5&63,6);b=expand(v>>11&31,5);}
                else if(fmt==1){r=expand(v&31,5);g=expand(v>>5&31,5);b=expand(v>>10&31,5);a=v&0x8000?255:0;}
                else {r=expand(v&15,4);g=expand(v>>4&15,4);b=expand(v>>8&15,4);a=expand(v>>12,4);}
            }
            dst[size_t(y)*w+x]=a<<24|r<<16|g<<8|b;
        }
    }
    return true;
}
bool NativeTexture::uploadPSP(const void *src,size_t bytes,uint32_t stride,uint32_t w,uint32_t h,uint32_t fmt){
    if(!w||!h||w>2048||h>2048)return false;
    std::vector<uint32_t> data(size_t(w)*h);
    if(!ConvertPSPPixels(src,bytes,stride,w,h,fmt,data.data(),data.size()))return false;
    // Do not change texels until outstanding GPU reads complete.
    if(texture_.texels&&!NT_SUCCESS(xsdk_gpu_wait(xsdk_gpu_fence(),1000)))return false;
    if(!texture_.texels||texture_.width!=w||texture_.height!=h){
        XsdkTexture next{};
        if(!NT_SUCCESS(xsdk_texture_create(&next,XSDK_FORMAT_A8R8G8B8,w,h,1,true)))return false;
        if(texture_.texels)xsdk_texture_free(&texture_);
        texture_=next;
    }
    xsdk_texture_upload(&texture_,0,data.data(),w*4);
    xsdk_gpu_invalidate(texture_.address,texture_.size_bytes);
    return true;
}
bool NativeTexture::bind(uint32_t slot,bool linear,bool u,bool v)const{
    if(!texture_.texels||slot>=32)return false;
    XsdkSampler s{};s.mag_filter=s.min_filter=linear?XSDK_FILTER_LINEAR:XSDK_FILTER_POINT;
    s.mip_filter=XSDK_FILTER_POINT;s.address_u=u?XSDK_ADDRESS_CLAMP:XSDK_ADDRESS_WRAP;s.address_v=v?XSDK_ADDRESS_CLAMP:XSDK_ADDRESS_WRAP;
    XsdkSamplerState state;xsdk_texture_sampler_state(&state,&s);xsdk_gpu_set_texture(slot,&texture_,&state);return true;
}
bool NativeTexture::destroy(uint32_t timeout){
    if(!texture_.texels)return true;
    if(!NT_SUCCESS(xsdk_gpu_wait(xsdk_gpu_fence(),timeout)))return false;
    xsdk_texture_free(&texture_);texture_={};return true;
}
}
