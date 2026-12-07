// SPDX-License-Identifier: GPL-2.0-or-later
#include "uniform_state_xsdk.h"
#include "GPU/GPUState.h"
#include <cmath>
namespace DX9 {
static std::vector<float> color(uint32_t c,float a=0){return {float(c&255)/255,float((c>>8)&255)/255,float((c>>16)&255)/255,a};}
static std::vector<float> matrix43(const float *m){
    return {m[0],m[1],m[2],0,m[3],m[4],m[5],0,m[6],m[7],m[8],0,m[9],m[10],m[11],1};
}
static std::vector<float> vec3(const float *p){return {p[0],p[1],p[2]};}
bool CollectGEUniforms(NativeUniformValues &vs,NativeUniformValues &ps){
    vs.clear();ps.clear();
    auto &proj=vs["u_proj"];proj.assign(gstate.projMatrix,gstate.projMatrix+16);
    if(gstate_c.vpHeight<0){proj[5]=-proj[5];proj[13]=-proj[13];}
    if(gstate_c.vpWidth<0){proj[0]=-proj[0];proj[12]=-proj[12];}
    if(gstate_c.curRTWidth>0&&gstate_c.curRTHeight>0){
        // Keep original PPSSPP DX9 orthographic convention; verify depth on console.
        vs["u_proj_through"]={2.f/gstate_c.curRTWidth,0,0,0,0,-2.f/gstate_c.curRTHeight,0,0,0,0,2,0,-1,1,-1,1};
    }
    vs["u_world"]=matrix43(gstate.worldMatrix);
    vs["u_view"]=matrix43(gstate.viewMatrix);
    vs["u_texmtx"]=matrix43(gstate.tgenMatrix);
    for(int i=0;i<8;i++)vs["u_bone"+std::to_string(i)]=matrix43(gstate.boneMatrix+12*i);
    vs["u_fogcoef"]={getFloat24(gstate.fog1),getFloat24(gstate.fog2)};
    ps["u_fogcolor"]=color(gstate.fogcolor);
    ps["u_texenv"]=color(gstate.texenvcolor);
    ps["u_alphacolorref"]=color(gstate.getColorTestRef(),gstate.getAlphaTestRef()/255.f);
    ps["u_colormask"]=color(gstate.colormask);
    if(gstate_c.curTextureWidth>0&&gstate_c.curTextureHeight>0){
        const float iw=1.f/gstate_c.curTextureWidth,ih=1.f/gstate_c.curTextureHeight;
        if(gstate.isModeThrough()){
            vs["u_uvscaleoffset"]={gstate_c.uv.uScale*iw,gstate_c.uv.vScale*ih,gstate_c.uv.uOff*iw,gstate_c.uv.vOff*ih};
        }else{
            const float wf=gstate.getTextureWidth(0)*iw,hf=gstate.getTextureHeight(0)*ih;
            if(gstate.getUVGenMode()==GE_TEXMAP_TEXTURE_COORDS||gstate.getUVGenMode()==GE_TEXMAP_UNKNOWN){
                static const float scale[]={1.f,255.f/128.f,65535.f/32768.f,1.f};
                float f=scale[(gstate.vertType&GE_VTYPE_TC_MASK)>>GE_VTYPE_TC_SHIFT];
                vs["u_uvscaleoffset"]={gstate_c.uv.uScale*f*wf,gstate_c.uv.vScale*f*hf,gstate_c.uv.uOff*wf,gstate_c.uv.vOff*hf};
            }else vs["u_uvscaleoffset"]={wf,hf,0,0};
        }
    }
    vs["u_ambient"]=color(gstate.ambientcolor,gstate.getAmbientA()/255.f);
    vs["u_matambientalpha"]=color(gstate.materialambient,gstate.getMaterialAmbientA()/255.f);
    vs["u_matdiffuse"]=color(gstate.materialdiffuse);
    vs["u_matemissive"]=color(gstate.materialemissive);
    vs["u_matspecular"]=color(gstate.materialspecular,getFloat24(gstate.materialspecularcoef));
    for(int i=0;i<4;i++){
        const std::string n=std::to_string(i);
        auto p=vec3(gstate_c.lightpos[i]);
        if(gstate.isDirectionalLight(i)){
            float len=std::sqrt(p[0]*p[0]+p[1]*p[1]+p[2]*p[2]);
            if(len>0)for(auto &v:p)v/=len;
        }
        vs["u_lightpos"+n]=p;
        vs["u_lightdir"+n]=vec3(gstate_c.lightdir[i]);
        vs["u_lightatt"+n]=vec3(gstate_c.lightatt[i]);
        vs["u_lightangle"+n]={gstate_c.lightangle[i]};
        vs["u_lightspotCoef"+n]={gstate_c.lightspotCoef[i]};
        vs["u_lightambient"+n]=vec3(gstate_c.lightColor[0][i]);
        vs["u_lightdiffuse"+n]=vec3(gstate_c.lightColor[1][i]);
        vs["u_lightspecular"+n]=vec3(gstate_c.lightColor[2][i]);
    }
    return true;
}
}
