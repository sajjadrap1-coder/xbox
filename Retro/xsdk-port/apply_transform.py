#!/usr/bin/env python3
"""Select native drawing from the original PPSSPP transform pipeline.
Preserve the DX9 branch and original PSP decoding/batching logic.
The native texture/framebuffer manager must install a draw preparation hook."""
from pathlib import Path
import sys
root=Path(sys.argv[1])/"GPU/Directx9"
def swap(s,a,b):
    if s.count(a)!=1: raise RuntimeError("expected one occurrence: "+a[:80])
    return s.replace(a,b,1)
def branch(s,a,b,new=""):
    start=s.index(a);end=s.index(b,start+len(a))
    return s[:start]+"#ifdef TARASHEH_XSDK\n"+new+"\n#else\n"+s[start:end]+"#endif\n\n"+s[end:]
p=root/"TransformPipelineDX9.h"
s=p.read_text()
s=swap(s,"#include <d3d9.h>",'#ifdef TARASHEH_XSDK\n#include "render_bridge_xsdk.h"\n#include "native_targets.h"\n#include "display_xsdk.h"\n#else\n#include <d3d9.h>\n#endif')
s=branch(s,"// Don't bother storing information","// Handles transform, lighting and drawing.")
s=swap(s,"std::map<u32, VertexArrayInfoDX9 *> vai_;","#ifdef TARASHEH_XSDK\n\tNativeRenderBridge nativeRenderer_;\n#else\n\tstd::map<u32, VertexArrayInfoDX9 *> vai_;\n#endif")
s=swap(s,"void InitDeviceObjects();",'''void InitDeviceObjects();
#ifdef TARASHEH_XSDK
    // Called by native framebuffer/texture manager before any native draw.
    // Return false for unsupported textures or unavailable render targets.
    typedef bool (*NativePrepareDraw)(uint32_t&,uint32_t&,float&,float&,float&,float&,uint32_t&,uint32_t&);
    void SetNativePrepareDraw(NativePrepareDraw prepare) { nativePrepare_=prepare; }
    bool CopyNativeDisplay(uint32_t address,uint32_t stride,uint32_t format) {
        Flush(); std::string error;
        return nativeDisplay_.copy(nativeTargets_.findDisplay(address,stride,format),address,stride,format,error);
    }
#endif''')
s=swap(s,"NativeRenderBridge nativeRenderer_;","NativeRenderBridge nativeRenderer_;\n\tNativePrepareDraw nativePrepare_=nullptr;\n\tNativeTargets nativeTargets_;\n\tNativeDisplay nativeDisplay_;")
p.write_text(s)
p=root/"TransformPipelineDX9.cpp"
s=p.read_text()
for h in ["helper/dx_state.h","GPU/Directx9/TextureCacheDX9.h","GPU/Directx9/ShaderManagerDX9.h","GPU/Directx9/GPU_DX9.h"]:
    a='#include "'+h+'"'
    s=swap(s,a,"#ifndef TARASHEH_XSDK\n"+a+"\n#endif")
s=branch(s,"const D3DPRIMITIVETYPE glprim[8]","enum {\n\tVERTEX_BUFFER_MAX")
s=swap(s,"#ifndef _XBOX\n// Check for max first","#if !defined(_XBOX) || defined(TARASHEH_XSDK)\n// Check for max first")
s=swap(s,"decJitCache_ = new VertexDecoderJitCache();","#ifdef TARASHEH_XSDK\n\tdecJitCache_ = nullptr; // portable decoder until PPC JIT ABI is verified\n#else\n\tdecJitCache_ = new VertexDecoderJitCache();\n#endif")
s=swap(s,"void TransformDrawEngineDX9::DestroyDeviceObjects() {\n\tClearTrackedVertexArrays();","void TransformDrawEngineDX9::DestroyDeviceObjects() {\n\tClearTrackedVertexArrays();\n#ifdef TARASHEH_XSDK\n    if(!nativeDisplay_.destroy()) ERROR_LOG(G3D,\"Native display retirement failed\");\n    if(!nativeTargets_.destroy()) ERROR_LOG(G3D,\"Native target retirement failed\");\n#endif")
s=branch(s,"namespace {\nusing namespace DX9;","VertexDecoderDX9 *TransformDrawEngineDX9::GetVertexDecoder")
s=swap(s,"hash = __rotl(hash, 13);","hash = __rotl(hash, 13);") if s.count("hash = __rotl(hash, 13);")==1 else s
s=s.replace("hash = __rotl(hash, 13);","hash = (hash << 13) | (hash >> 19);")
s=branch(s,"void TransformDrawEngineDX9::ClearTrackedVertexArrays()","void TransformDrawEngineDX9::DoFlush()",'''void TransformDrawEngineDX9::ClearTrackedVertexArrays() {
    if(!nativeRenderer_.clear()) ERROR_LOG(G3D,"Native GPU cache retirement timed out");
}
void TransformDrawEngineDX9::DecimateTrackedVertexArrays() {}''')
s=branch(s,"void TransformDrawEngineDX9::DoFlush()","bool TransformDrawEngineDX9::TestBoundingBox",'''void TransformDrawEngineDX9::DoFlush() {
    gpuStats.numFlushes++;
    // One queued PSP draw at a time during native bring-up, so the existing
    // decoder cannot overflow by merging sparse vertex ranges.
    uint32_t tw=0,th=0,lw=0,lh=0;float rx=0,ry=0,rw=0,rh=0;
    bool ok=dec_ && numDrawCalls==1 && (nativePrepare_ ?
        nativePrepare_(tw,th,rx,ry,rw,rh,lw,lh) : nativeTargets_.prepare(tw,th,rx,ry,rw,rh,lw,lh));
    if(ok){
        const auto &dc=drawCalls[0];
        const unsigned span=unsigned(dc.indexUpperBound)-unsigned(dc.indexLowerBound)+1;
        const int stride=dec_->GetDecVtxFmt().stride;
        ok=dc.indexUpperBound>=dc.indexLowerBound && span<=65535 &&
            stride>0 && span<=DECODED_VERTEX_BUFFER_SIZE/unsigned(stride);
        if(ok){
            DecodeVerts();
            GEPrimitiveType prim=indexGen.Prim();
            bool indexed=!indexGen.SeenOnlyPurePrims()||dc.inds!=nullptr||prim==GE_PRIM_RECTANGLES;
            int vertices=indexGen.MaxIndex();
            int indices=indexed?indexGen.VertexCount():0;
            if(prim==GE_PRIM_TRIANGLE_STRIP&&indexed)prim=GE_PRIM_TRIANGLES;
            std::string error;
            ok=vertices>0&&indices>=0&&nativeRenderer_.drawDecoded(prim,dc.vertType,
                dec_->GetDecVtxFmt(),decoded,vertices,indexed?decIndex:nullptr,indices,
                tw,th,rx,ry,rw,rh,lw,lh,nullptr,0,error);
            if(!ok) ERROR_LOG(G3D,"Native draw rejected: %s",error.c_str());
        }
    }
    if(!ok) ERROR_LOG(G3D,"Native draw incomplete or unsupported");
    indexGen.Reset();collectedVerts=0;numDrawCalls=0;vertexCountInDrawCalls=0;prevPrim_=GE_PRIM_INVALID;
}''')
s=swap(s,"if (vertexCount == 0)\n\t\treturn;",'''#ifdef TARASHEH_XSDK
    if(prim==GE_PRIM_KEEP_PREVIOUS)prim=prevPrim_;
    if(numDrawCalls)Flush();
    if(prim<GE_PRIM_POINTS||prim>GE_PRIM_RECTANGLES||vertexCount<1||vertexCount>65535)return;
    if((prim==GE_PRIM_TRIANGLES&&vertexCount%3)||(prim==GE_PRIM_LINES&&vertexCount%2)||
       (prim==GE_PRIM_RECTANGLES&&vertexCount%2)||
       ((prim==GE_PRIM_TRIANGLE_STRIP||prim==GE_PRIM_TRIANGLE_FAN)&&vertexCount<3)||
       (prim==GE_PRIM_LINE_STRIP&&vertexCount<2))return;
#endif
\tif (vertexCount == 0)
\t\treturn;''')
# Existing logs reference PPC emitter types but no proprietary device API in native branch.
p.write_text(s)
print("Native TransformPipelineDX9 selected, original DX9 branch preserved")

# Hook the real display event, not a standalone executable.
p=root/"GPU_DX9.h"
s=p.read_text()
s=swap(s,"TransformDrawEngineDX9 transformDraw_;",'''TransformDrawEngineDX9 transformDraw_;
#ifdef TARASHEH_XSDK
    uint32_t nativeDisplayAddress_=0x04000000;
    uint32_t nativeDisplayStride_=512;
    uint32_t nativeDisplayFormat_=3;
#endif''')
p.write_text(s)
p=root/"GPU_DX9.cpp"
s=p.read_text()
s=swap(s,"framebufferManager_.SetDisplayFramebuffer(framebuf, stride, format);",'''#ifdef TARASHEH_XSDK
    nativeDisplayAddress_=framebuf;nativeDisplayStride_=stride;nativeDisplayFormat_=format;
#else
    framebufferManager_.SetDisplayFramebuffer(framebuf, stride, format);
#endif''')
s=branch(s,"void DIRECTX9_GPU::CopyDisplayToOutputInternal()","// Maybe should write this in ASM...",'''void DIRECTX9_GPU::CopyDisplayToOutputInternal() {
    if(!transformDraw_.CopyNativeDisplay(nativeDisplayAddress_,nativeDisplayStride_,nativeDisplayFormat_))
        ERROR_LOG(G3D,"Native PSP display composition failed");
    gstate_c.textureChanged=true;
}''')
p.write_text(s)
print("Native display event integrated in GPU_DX9")
