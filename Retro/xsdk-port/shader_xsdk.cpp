// SPDX-License-Identifier: GPL-2.0-or-later
#include "shader_xsdk.h"
#include "legacy_hlsl.h"
#include "xsdk/gpu.h"
#include "glslang/Public/ShaderLang.h"
#include "glslang/Public/ResourceLimits.h"
#include "SPIRV/GlslangToSpv.h"
#include <vector>
#include <algorithm>
#include <mutex>

namespace DX9 {
static std::mutex compilerMutex;
static bool initialized=false;
static bool compile(const char *source,EShLanguage stage,XsdkXscShader &result,std::vector<UniformBlock>& blocks,std::string &error) {
    std::lock_guard<std::mutex> lock(compilerMutex);
    if(!initialized){initialized=glslang::InitializeProcess();if(!initialized){error="glslang init failed";return false;}}
    const EShMessages messages=EShMessages(EShMsgSpvRules|EShMsgVulkanRules|EShMsgReadHlsl|EShMsgHlslDX9Compatible);
    std::string normalized=NormalizeLegacyHLSL(source,stage==EShLangVertex);
    const char *input=normalized.c_str();
    glslang::TShader shader(stage);
    shader.setStrings(&input,1);
    shader.setEntryPoint("main");shader.setSourceEntryPoint("main");
    shader.setEnvInput(glslang::EShSourceHlsl,stage,glslang::EShClientVulkan,100);
    shader.setEnvClient(glslang::EShClientVulkan,glslang::EShTargetVulkan_1_0);
    shader.setEnvTarget(glslang::EShTargetSpv,glslang::EShTargetSpv_1_0);
    shader.setAutoMapBindings(true);shader.setAutoMapLocations(true);
    shader.setHlslIoMapping(true);
    shader.setEnvTargetHlslFunctionality1();
    if(!shader.parse(GetDefaultResources(),100,false,messages)){error=shader.getInfoLog();return false;}
    glslang::TProgram program;program.addShader(&shader);
    if(!program.link(messages)){error=program.getInfoLog();return false;}
    std::vector<unsigned int> words;
    glslang::SpvOptions spv;spv.disableOptimizer=false;
    glslang::GlslangToSpv(*program.getIntermediate(stage),words,&spv);
    if(words.empty()){error="empty SPIR-V";return false;}
    if(!ReflectUniformBlocks(words.data(),words.size(),blocks)){error="unsupported SPIR-V uniform layout";return false;}
    XsdkXscOptions options;xsdk_xsc_default_options(&options);options.optimize=true;
    if(xsdk_xsc_compile(words.data(),words.size(),&options,&result)!=XSDK_XSC_OK){
        error=result.message;xsdk_xsc_free(&result);result=XsdkXscShader{};return false;
    }
    // Literal constants are handled here; additional loop/array/clip requirements
    // must be implemented by the draw-state path before accepting such shaders.
    for(size_t i=0;i<result.need_count;i++)if(result.needs[i].kind!=XSDK_XSC_LITERAL){
        error="shader needs nonliteral runtime state";xsdk_xsc_free(&result);result=XsdkXscShader{};return false;
    }
    return true;
}
bool NativeShaderPair::build(const char *vs,const char *ps,const XsdkVertexElement *layout,uint32_t count,const uint32_t *strides,std::string &error){
    if(ready_||vcOwned_||pcOwned_||!vs||!ps||!layout||!count||!strides){error="invalid shader pair";return false;}
    if(!compile(vs,EShLangVertex,vc_,vb_,error))return false;
    vcOwned_=true;
    if(!compile(ps,EShLangFragment,pc_,pb_,error)){destroy();return false;}
    pcOwned_=true;
    NTSTATUS st=xsdk_shader_load(&vs_,reinterpret_cast<const uint32_t*>(vc_.container),uint32_t(vc_.container_bytes));
    if(NT_SUCCESS(st))st=xsdk_shader_load(&ps_,reinterpret_cast<const uint32_t*>(pc_.container),uint32_t(pc_.container_bytes));
    if(NT_SUCCESS(st))st=xsdk_shader_set_vertex_layout(&vs_,layout,count,strides);
    if(NT_SUCCESS(st))st=xsdk_shader_link(&vs_,&ps_);
    if(!NT_SUCCESS(st)){error="native shader load/layout/link failed";destroy();return false;}
    ready_=true;return true;
}
bool NativeShaderPair::bind() const{
    if(!ready_)return false;
    xsdk_gpu_set_shaders(&vs_,&ps_);
    for(unsigned stage=0;stage<2;stage++){
        const XsdkXscShader &s=stage?pc_:vc_;
        for(size_t i=0;i<s.need_count;i++){
            const auto &n=s.needs[i];float v[4]={float(n.value[0]),float(n.value[1]),float(n.value[2]),float(n.value[3])};
            if(stage)xsdk_gpu_set_pixel_constants(n.reg,v,1);else xsdk_gpu_set_vertex_constants(n.reg,v,1);
        }
    }
    return true;
}
bool NativeShaderPair::uniform(bool pixel,const char *name,const float *values,uint32_t registers) const{
    if(!ready_||!name||!values||!registers)return false;
    XsdkShaderConstant c{};
    if(!xsdk_shader_constant(pixel?&ps_:&vs_,name,XSDK_SHADER_FLOAT,&c)||registers>c.count)return false;
    if(pixel)xsdk_gpu_set_pixel_constants(c.index,values,registers);else xsdk_gpu_set_vertex_constants(c.index,values,registers);
    return true;
}
bool NativeShaderPair::uniformBlocks(bool pixel,const std::map<std::string,std::vector<float>>& values,std::string& error) const {
    if(!ready_)return false;
    const auto &blocks=pixel?pb_:vb_;const auto &compiled=pixel?pc_:vc_;
    for(size_t i=0;i<compiled.resource_count;i++){
        const auto &r=compiled.resources[i];
        if(r.kind==XSDK_XSC_SAMPLER)continue;
        if(r.kind!=XSDK_XSC_UNIFORM_BUFFER||!r.regs||r.regs>256||r.reg>256-r.regs){error="unsupported shader resource";return false;}
        const UniformBlock *block=nullptr;
        for(const auto &b:blocks)if(b.set==r.set&&b.binding==r.binding){block=&b;break;}
        if(!block){error="uniform block missing";return false;}
        std::vector<float> packed(r.regs*4,0.0f);
        for(const auto &m:block->members){
            auto v=values.find(m.name);
            if(v==values.end()||v->second.size()<m.words||m.offset>packed.size()||m.words>packed.size()-m.offset){error="missing or invalid uniform: "+m.name;return false;}
            std::copy_n(v->second.begin(),m.words,packed.begin()+m.offset);
        }
        if(pixel)xsdk_gpu_set_pixel_constants(r.reg,packed.data(),r.regs);else xsdk_gpu_set_vertex_constants(r.reg,packed.data(),r.regs);
    }
    return true;
}
bool NativeShaderPair::destroy(uint32_t timeout){
    if((vs_.microcode||ps_.microcode)&&!NT_SUCCESS(xsdk_gpu_wait(xsdk_gpu_fence(),timeout)))return false;
    if(vs_.microcode)xsdk_shader_free(&vs_);
    if(ps_.microcode)xsdk_shader_free(&ps_);
    if(vcOwned_)xsdk_xsc_free(&vc_);
    if(pcOwned_)xsdk_xsc_free(&pc_);
    vb_.clear();pb_.clear();vs_={};ps_={};vc_={};pc_={};ready_=vcOwned_=pcOwned_=false;return true;
}
}
