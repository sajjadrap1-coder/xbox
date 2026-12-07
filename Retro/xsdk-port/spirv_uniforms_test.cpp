// SPDX-License-Identifier: GPL-2.0-or-later
#include "spirv_uniforms.h"
#include <fstream>
#include <cstdio>
#include <iterator>
int main(int argc,char **argv){
    if(argc<2)return 2;
    unsigned count=0,fields=0;
    for(int i=1;i<argc;i++){
        std::ifstream f(argv[i],std::ios::binary);
        if(!f)return 2;
        std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{});
        if(b.size()%4)return 2;
        std::vector<uint32_t> words(b.size()/4);
        for(size_t j=0;j<words.size();j++)for(unsigned k=0;k<4;k++)words[j]|=uint32_t(b[j*4+k])<<(8*k);
        std::vector<DX9::UniformBlock> blocks;
        if(!DX9::ReflectUniformBlocks(words.data(),words.size(),blocks)){
            printf("FAIL %s\n",argv[i]);return 1;
        }
        printf("PASS %s: %zu blocks\n",argv[i],blocks.size());++count;
        for(const auto &block:blocks)for(const auto &m:block.members){
            printf("  set=%u binding=%u %s offset=%u words=%u\n",block.set,block.binding,m.name.c_str(),m.offset,m.words);++fields;
        }
        // Confirm projection matrix register offsets for the original known fixtures.
        std::string name=argv[i];
        if(name.find("hw_color.vert.hlsl.spv")!=std::string::npos){
            bool projection=false,world=false,view=false;
            for(const auto &block:blocks)for(const auto &m:block.members){
                if(m.name=="u_proj")projection=m.offset==0&&m.words==16;
                if(m.name=="u_world")world=m.offset==20&&m.words==16;
                if(m.name=="u_view")view=m.offset==36&&m.words==16;
            }
            if(!projection||!world||!view)return 1;
        }
    }
    printf("PASS %u modules, %u reflected fields\n",count,fields);
    return 0;
}
