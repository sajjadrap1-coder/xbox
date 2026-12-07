// SPDX-License-Identifier: GPL-2.0-or-later
#include "vertex_layout_xsdk.h"
namespace DX9 {
static bool add(unsigned fmt,unsigned off,unsigned usage,unsigned index,unsigned stride,XsdkVertexElement (&out)[7],unsigned &n){
    if(fmt==DEC_NONE)return true;
    if(n>=7||off%4||off>=stride)return false;
    XsdkVertexElement e{};
    e.usage=usage;e.usage_index=index;e.offset_bytes=off;
    unsigned bytes=0;
    if(fmt>=DEC_FLOAT_1&&fmt<=DEC_FLOAT_4){e.format=XSDK_VERTEX_FLOAT1+fmt-DEC_FLOAT_1;bytes=4*(fmt-DEC_FLOAT_1+1);}
    else if(fmt==DEC_S8_3||(fmt>=DEC_U8_1&&fmt<=DEC_U8_4)||fmt==DEC_U8A_2){
        bytes=4;
        e.format=fmt==DEC_S8_3?XSDK_VERTEX_BYTE4N:fmt==DEC_U8A_2?XSDK_VERTEX_UBYTE4:XSDK_VERTEX_UBYTE4N;
        // Byte arrays in a native BE word run from high to low bits.
        if(usage==XSDK_USAGE_COLOR){
            if(fmt!=DEC_U8_4)return false;
            // Old DX9 decoder emits A,R,G,B; GPU sees low-to-high B,G,R,A.
            e.components[0]=XSDK_COMPONENT_Z;e.components[1]=XSDK_COMPONENT_Y;
            e.components[2]=XSDK_COMPONENT_X;e.components[3]=XSDK_COMPONENT_W;
        }else{
            e.components[0]=XSDK_COMPONENT_W;e.components[1]=XSDK_COMPONENT_Z;
            e.components[2]=XSDK_COMPONENT_Y;e.components[3]=XSDK_COMPONENT_X;
        }
    }else if(fmt==DEC_S16_3||(fmt>=DEC_U16_1&&fmt<=DEC_U16_4)||fmt==DEC_U16A_2){
        const bool wide=fmt==DEC_S16_3||fmt==DEC_U16_3||fmt==DEC_U16_4;
        bytes=wide?8:4;
        e.format=fmt==DEC_S16_3?XSDK_VERTEX_SHORT4N:fmt==DEC_U16A_2?XSDK_VERTEX_USHORT2:wide?XSDK_VERTEX_USHORT4N:XSDK_VERTEX_USHORT2N;
        e.components[0]=XSDK_COMPONENT_Y;e.components[1]=XSDK_COMPONENT_X;
        if(wide){e.components[2]=XSDK_COMPONENT_W;e.components[3]=XSDK_COMPONENT_Z;}
    }else return false;
    if(bytes>stride-off)return false;
    out[n++]=e;return true;
}
unsigned NativeDecodedLayout(const DecVtxFormat &f,XsdkVertexElement (&out)[7]){
    if(f.stride<=0||f.stride%4||f.stride>1020||!f.posfmt)return 0;
    unsigned n=0,s=unsigned(f.stride);
    if(!add(f.w0fmt,f.w0off,XSDK_USAGE_BLENDWEIGHT,0,s,out,n)||
       !add(f.w1fmt,f.w1off,XSDK_USAGE_BLENDWEIGHT,1,s,out,n)||
       !add(f.uvfmt,f.uvoff,XSDK_USAGE_TEXCOORD,0,s,out,n)||
       !add(f.c0fmt,f.c0off,XSDK_USAGE_COLOR,0,s,out,n)||
       !add(f.c1fmt,f.c1off,XSDK_USAGE_COLOR,1,s,out,n)||
       !add(f.nrmfmt,f.nrmoff,XSDK_USAGE_NORMAL,0,s,out,n)||
       !add(f.posfmt,f.posoff,XSDK_USAGE_POSITION,0,s,out,n))return 0;
    return n;
}
}
