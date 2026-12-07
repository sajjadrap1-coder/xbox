// SPDX-License-Identifier: GPL-2.0-or-later
#include "draw_xsdk.h"
#include "GPU/ge_constants.h"
#include <cstring>

namespace DX9 {
static uint32_t align4(uint32_t n){return (n+3u)&~3u;}
static void upload(volatile uint32_t *dst,const void *data,uint32_t bytes) {
    const unsigned char *src=static_cast<const unsigned char*>(data);
    for(uint32_t i=0;i<bytes;i+=4){
        uint32_t word=0;
        uint32_t remain=bytes-i;
        memcpy(&word,src+i,remain<4?remain:4);
        dst[i/4]=word;
    }
}
static uint32_t nativePrim(int prim,uint32_t n){
    switch(prim){
        case GE_PRIM_POINTS:return n?XSDK_PRIMITIVE_POINT_LIST:0;
        case GE_PRIM_LINES:return n>=2&&n%2==0?XSDK_PRIMITIVE_LINE_LIST:0;
        case GE_PRIM_LINE_STRIP:return n>=2?XSDK_PRIMITIVE_LINE_STRIP:0;
        case GE_PRIM_TRIANGLES:case GE_PRIM_RECTANGLES:return n>=3&&n%3==0?XSDK_PRIMITIVE_TRIANGLE_LIST:0;
        case GE_PRIM_TRIANGLE_STRIP:return n>=3?XSDK_PRIMITIVE_TRIANGLE_STRIP:0;
        case GE_PRIM_TRIANGLE_FAN:return n>=3?XSDK_PRIMITIVE_TRIANGLE_FAN:0;
        default:return 0;
    }
}
bool NativeDrawStream::reserve(uint32_t bytes,Page *&page,uint32_t &offset){
    if(!bytes||bytes>Bytes)return false;
    Page *p=&pages_[current_];
    if(p->used>Bytes-bytes){
        p->fence=xsdk_gpu_fence();p->pending=true;
        current_=(current_+1)%Pages;p=&pages_[current_];
    }
    if(p->pending){
        if(!xsdk_gpu_fence_done(p->fence)&&!NT_SUCCESS(xsdk_gpu_wait(p->fence,1000)))return false;
        p->pending=false;p->used=0;
    }
    if(!p->mem){p->mem=xsdk_gpu_alloc(Bytes);if(!p->mem)return false;}
    page=p;offset=p->used;p->used+=bytes;return true;
}
bool NativeDrawStream::submit(int prim,const void *vertices,uint32_t count,uint32_t stride,const uint16_t *indices,uint32_t indexCount){
    if(!vertices||!count||!stride||stride%4||count>65535||indexCount>65535||(!indices&&indexCount)||(indices&&!indexCount))return false;
    uint32_t n=indices?indexCount:count;
    uint32_t mode=nativePrim(prim,n);
    if(!mode||stride>1020||count>Bytes/stride)return false;
    if(indices)for(uint32_t i=0;i<indexCount;++i)if(indices[i]>=count)return false;
    const uint32_t vb=count*stride,ib=align4(indexCount*2);
    if(vb>Bytes-ib)return false;
    Page *p=nullptr;uint32_t off=0;
    if(!reserve(vb+ib,p,off))return false;
    upload(p->mem+off/4,vertices,vb);
    if(indices)upload(p->mem+(off+vb)/4,indices,indexCount*2);
    const uint32_t addr=xsdk_gpu_address(p->mem)+off;
    xsdk_gpu_invalidate(addr,vb+ib);
    xsdk_gpu_set_vertices(0,addr,vb);
    if(indices)xsdk_gpu_draw_indexed(mode,addr+vb,indexCount,false);
    else xsdk_gpu_draw(mode,count);
    return true;
}
bool NativeDrawStream::destroy(uint32_t timeout){
    if(!NT_SUCCESS(xsdk_gpu_wait(xsdk_gpu_fence(),timeout)))return false;
    for(auto &p:pages_){if(p.mem)xsdk_gpu_free(p.mem);p=Page{};}
    current_=0;return true;
}
}
