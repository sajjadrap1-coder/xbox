// SPDX-License-Identifier: GPL-2.0-or-later
#include "GPU/GPUState.h"
#include "GPU/ge_constants.h"
#include "xsdk/gpu.h"
#include "state_xsdk.h"
#include <algorithm>
#include <cmath>

namespace DX9 {
static const uint32_t compare[8]={XSDK_COMPARE_NEVER,XSDK_COMPARE_ALWAYS,XSDK_COMPARE_EQUAL,XSDK_COMPARE_NOT_EQUAL,XSDK_COMPARE_LESS,XSDK_COMPARE_LESS_EQUAL,XSDK_COMPARE_GREATER,XSDK_COMPARE_GREATER_EQUAL};
static const uint32_t stencil[8]={XSDK_STENCIL_KEEP,XSDK_STENCIL_ZERO,XSDK_STENCIL_REPLACE,XSDK_STENCIL_INVERT,XSDK_STENCIL_INCREMENT_WRAP,XSDK_STENCIL_DECREMENT_WRAP,XSDK_STENCIL_KEEP,XSDK_STENCIL_KEEP};
static const uint32_t src[6]={XSDK_BLEND_DST_COLOR,XSDK_BLEND_ONE_MINUS_DST_COLOR,XSDK_BLEND_SRC_ALPHA,XSDK_BLEND_ONE_MINUS_SRC_ALPHA,XSDK_BLEND_DST_ALPHA,XSDK_BLEND_ONE_MINUS_DST_ALPHA};
static const uint32_t dst[6]={XSDK_BLEND_SRC_COLOR,XSDK_BLEND_ONE_MINUS_SRC_COLOR,XSDK_BLEND_SRC_ALPHA,XSDK_BLEND_ONE_MINUS_SRC_ALPHA,XSDK_BLEND_DST_ALPHA,XSDK_BLEND_ONE_MINUS_DST_ALPHA};
static const uint32_t op[5]={XSDK_BLEND_OP_ADD,XSDK_BLEND_OP_SUBTRACT,XSDK_BLEND_OP_REVERSE_SUBTRACT,XSDK_BLEND_OP_MIN,XSDK_BLEND_OP_MAX};
static uint32_t fixed(uint32_t rgb){return rgb==0?XSDK_BLEND_ZERO:rgb==0xffffff?XSDK_BLEND_ONE:XSDK_BLEND_CONSTANT_COLOR;}
static float clip(float x,float limit){return std::max(0.0f,std::min(x,limit));}
bool ApplyNativeDrawState(int prim,uint32_t tw,uint32_t th,float rx,float ry,float rw,float rh,uint32_t lw,uint32_t lh) {
    if(!tw||!th||!lw||!lh||!std::isfinite(rx)||!std::isfinite(ry)||!std::isfinite(rw)||!std::isfinite(rh)||rw<=0||rh<=0)return false;
    XsdkDepthStencil d={}; XsdkBlend b={}; XsdkRaster r={};
    d.depth_compare=XSDK_COMPARE_ALWAYS;d.stencil_compare=XSDK_COMPARE_ALWAYS;
    d.stencil_read_mask=0xff;d.stencil_write_mask=0xff;
    b.color_source=b.alpha_source=XSDK_BLEND_ONE;b.color_dest=b.alpha_dest=XSDK_BLEND_ZERO;
    b.color_op=b.alpha_op=XSDK_BLEND_OP_ADD;
    r.fill=XSDK_FILL_SOLID;r.front_clockwise=true;
    if(gstate.isModeClear()){
        d.depth_test=gstate.isClearModeDepthMask();d.depth_write=d.depth_test;
        if(gstate.isClearModeColorMask())b.write_mask|=XSDK_WRITE_RED|XSDK_WRITE_GREEN|XSDK_WRITE_BLUE;
        if(gstate.isClearModeAlphaMask()){
            b.write_mask|=XSDK_WRITE_ALPHA;d.stencil_test=true;
            d.stencil_fail=d.stencil_depth_fail=d.stencil_pass=XSDK_STENCIL_REPLACE;
        }
    }else{
        d.depth_test=gstate.isDepthTestEnabled();d.depth_write=d.depth_test&&gstate.isDepthWriteEnabled();
        d.depth_compare=compare[gstate.getDepthTestFunction()];
        if(gstate.isStencilTestEnabled()){
            d.stencil_test=true;d.stencil_compare=compare[gstate.getStencilTestFunction()];
            d.stencil_reference=gstate.getStencilTestRef();d.stencil_read_mask=gstate.getStencilTestMask();
            d.stencil_write_mask=uint8_t(~gstate.pmska);
            d.stencil_fail=stencil[gstate.getStencilOpSFail()];d.stencil_depth_fail=stencil[gstate.getStencilOpZFail()];d.stencil_pass=stencil[gstate.getStencilOpZPass()];
        }
        if((gstate.pmskc&255)<128)b.write_mask|=XSDK_WRITE_RED;
        if(((gstate.pmskc>>8)&255)<128)b.write_mask|=XSDK_WRITE_GREEN;
        if(((gstate.pmskc>>16)&255)<128)b.write_mask|=XSDK_WRITE_BLUE;
        if((gstate.pmska&255)<128)b.write_mask|=XSDK_WRITE_ALPHA;
        if(!gstate.isModeThrough()&&prim!=GE_PRIM_RECTANGLES&&gstate.isCullEnabled())r.cull=gstate.getCullMode()?XSDK_CULL_BACK:XSDK_CULL_FRONT;
        if(gstate.isAlphaBlendEnabled()){
            unsigned a=gstate.getBlendFuncA(),z=gstate.getBlendFuncB(),e=gstate.getBlendEq();
            if(e>=5||a>10||z>10||(a>=6&&a<=9)||(z>=6&&z<=9))return false;
            uint32_t fa=gstate.getFixA(),fb=gstate.getFixB();
            b.color_source=a==10?fixed(fa):src[a];b.color_dest=z==10?fixed(fb):dst[z];
            bool ac=b.color_source==XSDK_BLEND_CONSTANT_COLOR,bc=b.color_dest==XSDK_BLEND_CONSTANT_COLOR;
            if(ac&&bc&&fa!=fb){
                if((fa^fb)==0xffffff)b.color_dest=XSDK_BLEND_ONE_MINUS_CONSTANT_COLOR;
                else return false;
            }
            if(ac||bc){uint32_t color=ac?fa:fb;const float rgba[]={float(color&255)/255,float((color>>8)&255)/255,float((color>>16)&255)/255,1};xsdk_gpu_set_blend_constants(rgba);}
            b.color_op=op[e];
            // Keep alpha source separate: PSP alpha/stencil equivalence needs shader support.
        }
    }
    const float sx=rw/lw,sy=rh/lh;
    uint32_t x1=uint32_t(clip(std::floor(rx+gstate.getScissorX1()*sx),float(tw)));
    uint32_t y1=uint32_t(clip(std::floor(ry+gstate.getScissorY1()*sy),float(th)));
    uint32_t x2=uint32_t(clip(std::ceil(rx+(gstate.getScissorX2()+1)*sx),float(tw)));
    uint32_t y2=uint32_t(clip(std::ceil(ry+(gstate.getScissorY2()+1)*sy),float(th)));
    if(x2<=x1||y2<=y1)return false;
    float vx=rx,vy=ry,vw=rw,vh=rh,n=0,f=1;
    if(!gstate.isModeThrough()){
        float ax=getFloat24(gstate.viewportx1),ay=getFloat24(gstate.viewporty1);
        float bx=getFloat24(gstate.viewportx2),by=getFloat24(gstate.viewporty2);
        gstate_c.vpWidth=ax*2.f;gstate_c.vpHeight=-ay*2.f;
        vw=std::fabs(ax)*2*sx;vh=std::fabs(ay)*2*sy;
        vx=rx+(bx-float(gstate.offsetx&0xffff)/16-std::fabs(ax))*sx;
        vy=ry+rh-(by-float(gstate.offsety&0xffff)/16+std::fabs(ay))*sy;
        float zscale=getFloat24(gstate.viewportz1)/65535.0f,zoff=getFloat24(gstate.viewportz2)/65535.0f;
        n=clip(zoff-zscale,1);f=clip(zoff+zscale,1);
    }
    if(!std::isfinite(vx)||!std::isfinite(vy)||!std::isfinite(vw)||!std::isfinite(vh)||vw<=0||vh<=0||!std::isfinite(n)||!std::isfinite(f))return false;
    XsdkDepthStencilState ds;XsdkBlendState bs;XsdkRasterState rs;
    xsdk_gpu_depth_stencil_state(&ds,&d);xsdk_gpu_set_depth_stencil(&ds);
    xsdk_gpu_blend_state(&bs,&b);xsdk_gpu_set_blend(&bs);
    xsdk_gpu_raster_state(&rs,&r);xsdk_gpu_set_raster(&rs);
    xsdk_gpu_set_scissor(x1,y1,x2-x1,y2-y1);
    xsdk_gpu_set_viewport(vx,vy,vw,vh,n,f);
    return true;
}
}
