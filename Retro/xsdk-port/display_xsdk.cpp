// SPDX-License-Identifier: GPL-2.0-or-later
#include "display_xsdk.h"
#include "Core/MemMap.h"
#include "GPU/ge_constants.h"
#include "xsdk/gpu.h"
#include <algorithm>
#include <cstddef>
namespace DX9 {
struct DisplayVertex {float x,y,z,w,u,v;};
static const char vs[]=
"struct VS_IN {float4 position:POSITION;float2 uv:TEXCOORD0;};\n"
"struct VS_OUT {float4 position:SV_Position;float2 uv:TEXCOORD0;};\n"
"VS_OUT main(VS_IN i){VS_OUT o;o.position=i.position;o.uv=i.uv;return o;}\n";
static const char ps[]=
"sampler tex:register(s0);\n"
"float4 main(float2 uv:TEXCOORD0):SV_Target0{return float4(tex2D(tex,uv).rgb,1);}\n";
bool NativeDisplay::copy(FBO *source,uint32_t address,uint32_t stride,uint32_t format,std::string &error){
    const XsdkTexture *texture=nullptr;
    float u=1,v=1;
    if(source){
        int sw=0,sh=0;fbo_get_dimensions(source,&sw,&sh);
        if(sw<480||sh<272){error="display target too small";return false;}
        texture=fbo_get_color_texture(source);
        if(!texture){error="display target resolve failed";return false;}
        u=fbo_texture_u_scale(source)*480.f/sw;v=272.f/sh;
    }else{
        // PSP media decoders can write the display framebuffer directly in VRAM.
        if(stride<480||stride>2048||format>3){error="invalid display stride or format";return false;}
        const size_t size=size_t(stride)*272*(format==3?4:2);
        uint32_t a=address&0x3fffffff;
        bool vram=(a&0x3f800000)==0x04000000;
        bool valid=vram?size<=Memory::VRAM_SIZE-(a&0x1fffff):
            a>=0x08000000&&a-0x08000000<Memory::g_MemorySize&&size<=Memory::g_MemorySize-(a-0x08000000);
        if(!valid){error="display framebuffer outside memory";return false;}
        const uint8_t *p=Memory::GetPointer(address);
        if(!p||!pixels_.uploadPSP(p,size,stride,480,272,format)){error="display RAM upload failed";return false;}
    }
    if(!fbo_unbind()){error="display target unavailable";return false;}
    uint32_t tw=0,th=0;
    if(!fbo_active_size(tw,th)){error="display size unavailable";return false;}
    if(!ready_){
        XsdkVertexElement e[2]={};
        e[0].usage=XSDK_USAGE_POSITION;e[0].format=XSDK_VERTEX_FLOAT4;
        e[1].usage=XSDK_USAGE_TEXCOORD;e[1].format=XSDK_VERTEX_FLOAT2;e[1].offset_bytes=offsetof(DisplayVertex,u);
        uint32_t strides[XSDK_VERTEX_STREAMS]={sizeof(DisplayVertex)};
        if(!shader_.build(vs,ps,e,2,strides,error))return false;
        ready_=true;
    }
    const float scale=std::min(tw/480.f,th/272.f),w=480*scale,h=272*scale;
    xsdk_gpu_set_viewport((tw-w)*0.5f,(th-h)*0.5f,w,h,0,1);
    xsdk_gpu_set_scissor(0,0,tw,th);
    XsdkDepthStencil d={};d.depth_compare=d.stencil_compare=XSDK_COMPARE_ALWAYS;
    XsdkDepthStencilState ds;xsdk_gpu_depth_stencil_state(&ds,&d);xsdk_gpu_set_depth_stencil(&ds);
    XsdkBlend b={};b.color_source=b.alpha_source=XSDK_BLEND_ONE;b.color_dest=b.alpha_dest=XSDK_BLEND_ZERO;
    b.color_op=b.alpha_op=XSDK_BLEND_OP_ADD;b.write_mask=XSDK_WRITE_ALL;
    XsdkBlendState bs;xsdk_gpu_blend_state(&bs,&b);xsdk_gpu_set_blend(&bs);
    XsdkRaster r={};r.fill=XSDK_FILL_SOLID;r.cull=XSDK_CULL_NONE;
    XsdkRasterState rs;xsdk_gpu_raster_state(&rs,&r);xsdk_gpu_set_raster(&rs);
    if(!shader_.bind()){error="display shader bind failed";return false;}
    if(texture){
        XsdkSampler s={};s.min_filter=s.mag_filter=XSDK_FILTER_LINEAR;s.mip_filter=XSDK_FILTER_POINT;
        s.address_u=s.address_v=XSDK_ADDRESS_CLAMP;
        XsdkSamplerState ss;xsdk_texture_sampler_state(&ss,&s);xsdk_gpu_set_texture(0,texture,&ss);
    }else if(!pixels_.bind(0,true,true,true)){error="display texture bind failed";return false;}
    const DisplayVertex quad[]={{-1,1,0,1,0,0},{1,1,0,1,u,0},{-1,-1,0,1,0,v},{1,-1,0,1,u,v}};
    if(!stream_.submit(GE_PRIM_TRIANGLE_STRIP,quad,4,sizeof(DisplayVertex),nullptr,0)){error="display quad failed";return false;}
    return true;
}
bool NativeDisplay::destroy(uint32_t timeout){
    if(!stream_.destroy(timeout)||!shader_.destroy(timeout)||!pixels_.destroy(timeout))return false;
    ready_=false;return true;
}
}
