// SPDX-License-Identifier: GPL-2.0-or-later
#include "render_bridge_xsdk.h"
#include "uniform_state_xsdk.h"
#include "through_xsdk.h"
#include <cstddef>
#include "GPU/Directx9/VertexShaderGeneratorDX9.h"
#include "GPU/Directx9/PixelShaderGeneratorDX9.h"
#include <cstring>
namespace DX9 {
bool NativeRenderBridge::draw(int prim,uint32_t vertType,bool hwTransform,
    const XsdkVertexElement *layout,uint32_t layoutCount,const uint32_t *strides,
    const void *verts,uint32_t vertexCount,const uint16_t *indices,uint32_t indexCount,
    uint32_t tw,uint32_t th,float rx,float ry,float rw,float rh,uint32_t lw,uint32_t lh,
    const NativeUniform *uniforms,uint32_t uniformCount,std::string &error){
    if(!layout||!layoutCount||layoutCount>32||!strides||!strides[0]||
       (uniformCount&&!uniforms)){error="invalid draw layout";return false;}
    VertexShaderIDDX9 vsid;FragmentShaderIDDX9 fsid;
    ComputeVertexShaderIDDX9(&vsid,vertType,prim,hwTransform);
    ComputeFragmentShaderIDDX9(&fsid);
    std::vector<uint32_t> key;
    for(auto v:vsid.d)key.push_back(v);
    for(auto v:fsid.d)key.push_back(v);
    key.push_back(vertType);key.push_back(hwTransform);key.push_back(layoutCount);
    key.push_back(strides[0]);
    for(uint32_t i=0;i<layoutCount;i++){
        const auto &e=layout[i];
        if(e.stream!=0||e.per_instance){error="only stream zero is supported";return false;}
        key.insert(key.end(),{e.usage,e.usage_index,e.format,e.stream,e.offset_bytes,
            uint32_t(e.components[0]),uint32_t(e.components[1]),uint32_t(e.components[2]),uint32_t(e.components[3])});
    }
    auto it=cache_.find(key);
    if(it==cache_.end()){
        // Bound memory use on the 512 MB console. Retire only after a fence.
        if(cache_.size()>=128&&!clear()){error="GPU shader cache retirement timed out";return false;}
        std::vector<char> vs(65536),ps(65536);
        GenerateVertexShaderDX9(prim,vs.data(),hwTransform);
        GenerateFragmentShaderDX9(ps.data());
        Entry entry;entry.pair.reset(new NativeShaderPair);
        if(!entry.pair->build(vs.data(),ps.data(),layout,layoutCount,strides,entry.failure)){
            // Keep the failed pair owned until a successful destroy.
            if(entry.failure.empty())entry.failure="native shader compilation failed";
        }
        it=cache_.emplace(std::move(key),std::move(entry)).first;
    }
    if(!it->second.failure.empty()){error=it->second.failure;return false;}
    if(!ApplyNativeDrawState(prim,tw,th,rx,ry,rw,rh,lw,lh)){error="unsupported or empty GE draw state";return false;}
    if(!it->second.pair->bind()){error="shader pair not ready";return false;}
    NativeUniformValues values[2];
    if(!CollectGEUniforms(values[0],values[1])){error="cannot collect PSP GE uniforms";return false;}
    for(uint32_t i=0;i<uniformCount;i++){
        const auto &u=uniforms[i];
        if(!u.name||!u.registerData||!u.registers||u.registers>256){error="invalid uniform data";return false;}
        values[u.pixel?1:0][u.name]=std::vector<float>(u.registerData,u.registerData+4*u.registers);
    }
    if(!it->second.pair->uniformBlocks(false,values[0],error)||
       !it->second.pair->uniformBlocks(true,values[1],error))return false;
    if(!stream_.submit(prim,verts,vertexCount,strides[0],indices,indexCount)){
        error="native draw submission failed";return false;
    }
    return true;
}
bool NativeRenderBridge::drawDecoded(int prim,uint32_t vertType,const DecVtxFormat &fmt,
    const void *verts,uint32_t vertexCount,const uint16_t *indices,uint32_t indexCount,
    uint32_t tw,uint32_t th,float rx,float ry,float rw,float rh,uint32_t lw,uint32_t lh,
    const NativeUniform *uniforms,uint32_t uniformCount,std::string &error){
    if(vertType&GE_VTYPE_THROUGH){
        if(fmt.stride<=0||vertexCount>65535){error="invalid through-mode vertex count";return false;}
        std::vector<NativeSoftVertex> expanded;
        if(!BuildThroughVertices(verts,size_t(fmt.stride)*vertexCount,fmt,vertType,vertexCount,indices,indexCount,prim,expanded)){
            error="through-mode vertex conversion failed";return false;
        }
        XsdkVertexElement layout[4]={};
        layout[0].usage=XSDK_USAGE_POSITION;layout[0].format=XSDK_VERTEX_FLOAT4;layout[0].offset_bytes=offsetof(NativeSoftVertex,position);
        layout[1].usage=XSDK_USAGE_TEXCOORD;layout[1].format=XSDK_VERTEX_FLOAT3;layout[1].offset_bytes=offsetof(NativeSoftVertex,uv);
        layout[2].usage=XSDK_USAGE_COLOR;layout[2].format=XSDK_VERTEX_FLOAT4;layout[2].offset_bytes=offsetof(NativeSoftVertex,color);
        layout[3].usage=XSDK_USAGE_COLOR;layout[3].usage_index=1;layout[3].format=XSDK_VERTEX_FLOAT4;layout[3].offset_bytes=offsetof(NativeSoftVertex,secondary);
        uint32_t strides[XSDK_VERTEX_STREAMS]={sizeof(NativeSoftVertex)};
        return draw(prim,vertType,false,layout,4,strides,expanded.data(),uint32_t(expanded.size()),nullptr,0,tw,th,rx,ry,rw,rh,lw,lh,uniforms,uniformCount,error);
    }
    if(prim==GE_PRIM_RECTANGLES){error="non-through software transform path required";return false;}
    XsdkVertexElement layout[7]={};
    const unsigned n=NativeDecodedLayout(fmt,layout);
    if(!n){error="invalid decoded vertex layout";return false;}
    uint32_t strides[XSDK_VERTEX_STREAMS]={uint32_t(fmt.stride)};
    return draw(prim,vertType,true,layout,n,strides,verts,vertexCount,indices,indexCount,tw,th,rx,ry,rw,rh,lw,lh,uniforms,uniformCount,error);
}
bool NativeRenderBridge::clear(uint32_t timeout){
    for(auto it=cache_.begin();it!=cache_.end();){
        if(!it->second.pair->destroy(timeout))return false;
        it=cache_.erase(it);
    }
    return stream_.destroy(timeout);
}
}
