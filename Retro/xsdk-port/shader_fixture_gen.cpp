// SPDX-License-Identifier: GPL-2.0-or-later
// Host-only fixtures. Real PPSSPP generator implementations are linked below.
#include "GPU/GPUState.h"
#include "Core/Config.h"
#include "GPU/Directx9/VertexShaderGeneratorDX9.h"
#include "GPU/Directx9/PixelShaderGeneratorDX9.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <fstream>
#include "legacy_hlsl.h"
GPUgstate gstate;
GPUStateCache gstate_c;
GPUStatistics gpuStats;
Config g_Config;
Config::Config() {}
Config::~Config() {}
bool vertTypeIsSkinningEnabled(u32 t) {
    return !(g_Config.bSoftwareSkinning && !(t & GE_VTYPE_MORPHCOUNT_MASK)) && (t & GE_VTYPE_WEIGHT_MASK)!=GE_VTYPE_WEIGHT_NONE;
}
std::string StringFromFormat(const char *fmt,...) {
    char text[4096]; va_list ap;va_start(ap,fmt);vsnprintf(text,sizeof text,fmt,ap);va_end(ap);return text;
}
int main(int argc,char **argv) {
    if(argc!=2)return 2;
    const char *names[]={"clear","through_color","through_textured","hw_color","hw_textured","hw_alpha_test","hw_lighting","hw_fog"};
    for(unsigned i=0;i<sizeof(names)/sizeof(*names);i++){
        std::memset(&gstate,0,sizeof gstate);std::memset(&gstate_c,0,sizeof gstate_c);
        g_Config.bHardwareTransform=true;g_Config.bSoftwareSkinning=false;g_Config.bPrescaleUV=false;
        gstate.vertType=GE_VTYPE_POS_FLOAT|GE_VTYPE_COL_8888;
        if(i==0)gstate.clearmode=0x701;
        if(i==1||i==2)gstate.vertType|=GE_VTYPE_THROUGH;
        if(i==2||i==4||i==5){gstate.vertType|=GE_VTYPE_TC_FLOAT;gstate.textureMapEnable=1;gstate.texfunc=0x100|GE_TEXFUNC_MODULATE;}
        if(i==5){gstate.alphaTestEnable=1;gstate.alphatest=GE_COMP_GREATER|(128u<<8)|(255u<<16);}
        if(i==6){gstate.vertType|=GE_VTYPE_NRM_FLOAT;gstate.lightingEnable=1;}
        if(i==7)gstate.fogEnable=1;
        char vs[65536]={},ps[65536]={};
        DX9::GenerateVertexShaderDX9(GE_PRIM_TRIANGLES,vs,i>=3);
        DX9::GenerateFragmentShaderDX9(ps);
        std::string base=std::string(argv[1])+"/"+names[i];
        std::ofstream v(base+".vert.hlsl"),p(base+".frag.hlsl");
        v<<DX9::NormalizeLegacyHLSL(vs,true);p<<DX9::NormalizeLegacyHLSL(ps,false);
        if(!v||!p)return 1;
    }
}
