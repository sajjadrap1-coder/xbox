// SPDX-License-Identifier: GPL-2.0-or-later
#include "through_xsdk.h"
#include "GPU/GPUState.h"
#include <cstring>
#include <algorithm>
namespace DX9 {
static bool field(unsigned fmt,unsigned off,unsigned stride,unsigned bytes){
    return fmt==DEC_NONE||(off<=stride&&bytes<=stride-off);
}
bool BuildThroughVertices(const void *decoded,size_t bytes,const DecVtxFormat &fmt,uint32_t vt,uint32_t count,
 const uint16_t *idx,uint32_t n,int prim,std::vector<NativeSoftVertex>& out){
    out.clear();
    if(!(vt&GE_VTYPE_THROUGH)||!decoded||!count||count>65535||fmt.stride<=0||
       count>bytes/unsigned(fmt.stride)||(!idx&&n)||(idx&&!n))return false;
    const unsigned stride=fmt.stride;
    unsigned pb=fmt.posfmt==DEC_FLOAT_3?12:fmt.posfmt==DEC_S16_3?6:fmt.posfmt==DEC_S8_3?3:0;
    unsigned ub=fmt.uvfmt==DEC_FLOAT_2?8:fmt.uvfmt==DEC_U16A_2||fmt.uvfmt==DEC_U16_2?4:fmt.uvfmt==DEC_U8A_2||fmt.uvfmt==DEC_U8_2?2:0;
    unsigned cb=fmt.c0fmt==DEC_U8_4?4:fmt.c0fmt==DEC_FLOAT_4?16:0;
    if(!pb||(!ub&&fmt.uvfmt)||(!cb&&fmt.c0fmt)||!field(fmt.posfmt,fmt.posoff,stride,pb)||
        !field(fmt.uvfmt,fmt.uvoff,stride,ub)||!field(fmt.c0fmt,fmt.c0off,stride,cb))return false;
    const bool textured=gstate.isTextureMapEnabled()&&!gstate.isModeClear();
    if(textured&&(!gstate_c.curTextureWidth||!gstate_c.curTextureHeight))return false;
    const auto *base=static_cast<const unsigned char*>(decoded);
    auto read=[&](uint32_t i,NativeSoftVertex& v)->bool {
        if(i>=count)return false;
        const auto *p=base+size_t(i)*stride;
        v={};v.position[3]=1;v.uv[2]=1;
        if(fmt.posfmt==DEC_FLOAT_3){
            memcpy(v.position,p+fmt.posoff,12);
            // Old VertexReader normalizes through-mode Z.
            float z=v.position[2];if(!std::isfinite(z)||z<-2147483648.f||z>=2147483648.f)return false;
            v.position[2]=uint16_t(int32_t(z))/65535.f;
        }else if(fmt.posfmt==DEC_S16_3){
            int16_t a[3];memcpy(a,p+fmt.posoff,6);v.position[0]=a[0];v.position[1]=a[1];v.position[2]=uint16_t(a[2])/65535.f;
        }else{
            int8_t a[3];memcpy(a,p+fmt.posoff,3);v.position[0]=a[0];v.position[1]=a[1];v.position[2]=uint8_t(a[2])/255.f;
        }
        if(fmt.c0fmt==DEC_U8_4){const auto *c=p+fmt.c0off;v.color[0]=c[1]/255.f;v.color[1]=c[2]/255.f;v.color[2]=c[3]/255.f;v.color[3]=c[0]/255.f;}
        else if(fmt.c0fmt==DEC_FLOAT_4)memcpy(v.color,p+fmt.c0off,16);
        else{v.color[0]=gstate.getMaterialAmbientR()/255.f;v.color[1]=gstate.getMaterialAmbientG()/255.f;v.color[2]=gstate.getMaterialAmbientB()/255.f;v.color[3]=gstate.getMaterialAmbientA()/255.f;}
        if(textured){
            if(fmt.uvfmt==DEC_FLOAT_2)memcpy(v.uv,p+fmt.uvoff,8);
            else if(ub==4){uint16_t a[2];memcpy(a,p+fmt.uvoff,4);for(int j=0;j<2;j++)v.uv[j]=a[j]*(fmt.uvfmt==DEC_U16_2?1.f/32768.f:1.f);}
            else if(ub==2){for(int j=0;j<2;j++)v.uv[j]=p[fmt.uvoff+j]*(fmt.uvfmt==DEC_U8_2?1.f/128.f:1.f);}
            v.uv[0]/=gstate_c.curTextureWidth;v.uv[1]/=gstate_c.curTextureHeight;
            if(gstate_c.flipTexture)v.uv[1]=1-v.uv[1];
        }
        return true;
    };
    const uint32_t total=idx?n:count;
    if(total>65535)return false;
    if(prim==GE_PRIM_RECTANGLES){
        // Keep each upload inside the 2 MiB native draw arena.
        if(total%2||total>(2u*1024u*1024u/sizeof(NativeSoftVertex))/3u)return false;
        out.reserve(total*3);
        for(uint32_t i=0;i<total;i+=2){
            NativeSoftVertex a,b;if(!read(idx?idx[i]:i,a)||!read(idx?idx[i+1]:i+1,b)){out.clear();return false;}
            NativeSoftVertex q[4]={b,b,b,b};
            q[1].position[1]=a.position[1];q[1].uv[1]=a.uv[1];
            q[2].position[0]=a.position[0];q[2].position[1]=a.position[1];q[2].uv[0]=a.uv[0];q[2].uv[1]=a.uv[1];
            q[3].position[0]=a.position[0];q[3].uv[0]=a.uv[0];
            float x1=q[2].position[0],x2=q[0].position[0],y1=q[2].position[1],y2=q[0].position[1];
            if((x1<x2&&y1>y2)||(x1>x2&&y1<y2)){std::swap(q[1].uv[0],q[3].uv[0]);std::swap(q[1].uv[1],q[3].uv[1]);}
            for(unsigned j:{0u,1u,2u,3u,0u,2u})out.push_back(q[j]);
        }
    }else{
        if(total>2u*1024u*1024u/sizeof(NativeSoftVertex))return false;
        out.resize(total);
        for(uint32_t i=0;i<total;i++)if(!read(idx?idx[i]:i,out[i])){out.clear();return false;}
    }
    return !out.empty();
}
}
