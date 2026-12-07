// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <map>
#include <string>
#include <vector>
#include <cstring>
namespace DX9 {
struct UniformMember { std::string name; uint32_t offset=0, words=0; };
struct UniformBlock { uint32_t set=0,binding=0; std::vector<UniformMember> members; };
// Reflection for scalar/vector float32 and row-major 4x4 float matrices
// in the legacy HLSL globals block. Reject unsupported layouts.
inline bool ReflectUniformBlocks(const uint32_t *w,size_t n,std::vector<UniformBlock>& out){
    out.clear();
    if(!w||n<5||w[0]!=0x07230203)return false;
    struct Type { uint32_t op=0; std::vector<uint32_t> args; };
    struct Member { std::string name; uint32_t offset=~0u,stride=0; bool row=false,col=false; };
    struct Var {uint32_t type,id,storage;};
    std::map<uint32_t,Type> types;
    std::map<std::pair<uint32_t,uint32_t>,Member> members;
    std::map<uint32_t,uint32_t> sets,bindings;
    std::map<uint32_t,bool> blocks;
    std::vector<Var> vars;
    for(size_t i=5;i<n;){
        uint32_t len=w[i]>>16,op=w[i]&65535;
        if(!len||len>n-i)return false;
        const uint32_t *a=w+i+1;uint32_t k=len-1;
        if(op==6&&k>=3){
            std::string name;bool ended=false;
            for(uint32_t j=2;j<k&&!ended;j++)for(unsigned b=0;b<4;b++){
                char c=char(a[j]>>(8*b));if(!c){ended=true;break;}name+=c;
            }
            if(!ended)return false;
            members[{a[0],a[1]}].name=name;
        }else if(op==71&&k>=2){
            if(a[1]==2)blocks[a[0]]=true;
            if(a[1]==33&&k>=3)bindings[a[0]]=a[2];
            if(a[1]==34&&k>=3)sets[a[0]]=a[2];
        }else if(op==72&&k>=3){
            auto &m=members[{a[0],a[1]}];
            if(a[2]==35&&k>=4)m.offset=a[3];
            if(a[2]==7&&k>=4)m.stride=a[3];
            if(a[2]==4)m.row=true;
            if(a[2]==5)m.col=true;
        }else if((op==22||op==23||op==24||op==30||op==32)&&k>=1){
            auto &t=types[a[0]];t.op=op;t.args.assign(a+1,a+k);
        }else if(op==59&&k>=3)vars.push_back({a[0],a[1],a[2]});
        i+=len;
    }
    auto float32=[&](uint32_t id){auto it=types.find(id);return it!=types.end()&&it->second.op==22&&it->second.args.size()==1&&it->second.args[0]==32;};
    for(auto &v:vars){
        if(v.storage!=2)continue;
        auto p=types.find(v.type);
        if(p==types.end()||p->second.op!=32||p->second.args.size()!=2)return false;
        uint32_t sid=p->second.args[1];
        if(!blocks[sid])continue;
        auto t=types.find(sid);
        if(t==types.end()||t->second.op!=30||!bindings.count(v.id)||!sets.count(v.id))return false;
        UniformBlock block;block.binding=bindings[v.id];block.set=sets[v.id];
        for(uint32_t j=0;j<t->second.args.size();j++){
            uint32_t id=t->second.args[j];auto f=types.find(id);auto m=members.find({sid,j});
            if(f==types.end()||m==members.end()||m->second.name.empty()||m->second.offset==~0u||m->second.offset%4)return false;
            uint32_t words=0;
            if(float32(id))words=1;
            else if(f->second.op==23&&f->second.args.size()==2&&float32(f->second.args[0])&&f->second.args[1]>=2&&f->second.args[1]<=4)words=f->second.args[1];
            else if(f->second.op==24&&f->second.args.size()==2&&f->second.args[1]==4&&m->second.row&&!m->second.col&&m->second.stride==16){
                auto vec=types.find(f->second.args[0]);
                if(vec!=types.end()&&vec->second.op==23&&vec->second.args.size()==2&&vec->second.args[1]==4&&float32(vec->second.args[0]))words=16;
            }
            if(!words||m->second.offset/4>1024||words>1024-m->second.offset/4)return false;
            UniformMember field;field.name=m->second.name;field.offset=m->second.offset/4;field.words=words;
            block.members.push_back(field);
        }
        out.push_back(block);
    }
    return true;
}
}
