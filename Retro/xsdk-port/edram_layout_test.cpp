#include "edram_layout.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
static void check(const EdramLayout &a){
    int color[EdramLayout::Capacity],depth[EdramLayout::Capacity];
    for(int i=0;i<EdramLayout::Capacity;++i)color[i]=depth[i]=-1;
    for(int i=0;i<EdramLayout::MaxSlots;++i){
        const auto *s=a.get(i);if(!s)continue;
        assert(s->tiles&&s->color+s->tiles<=EdramLayout::Capacity&&s->depth+s->tiles<=EdramLayout::Capacity);
        for(unsigned j=s->color;j<s->color+s->tiles;++j){assert(color[j]<0&&depth[j]<0);color[j]=i;}
        for(unsigned j=s->depth;j<s->depth+s->tiles;++j){
            assert(color[j]<0);
            if(depth[j]>=0){const auto *p=a.get(depth[j]);assert(p->depth==s->depth&&p->tiles==s->tiles);}
            depth[j]=i;
        }
    }
}
int main(){
    EdramLayout a;assert(a.acquire(0)==-1&&a.acquire(1025)==-1);
    int display=a.acquire(720),p=a.acquire(102),q=a.acquire(102,p),r=a.acquire(102,q);
    assert(display>=0&&p>=0&&q>=0&&r>=0);assert(a.acquire(103,p)==-1);check(a);
    uint32_t base=a.get(p)->depth;assert(a.get(q)->depth==base&&a.get(r)->depth==base);
    assert(a.release(p));assert(a.get(q)->depth==base);check(a);
    assert(a.release(q));assert(a.get(r)->depth==base);check(a);
    unsigned allocations=0,shared=0,rejections=0;
    for(unsigned n=0;n<100000;++n){
        if(rand()%2){int parent=rand()%EdramLayout::MaxSlots;auto *s=a.get(parent);bool share=s&&rand()%2;
            int id=share?a.acquire(s->tiles,parent):a.acquire(1+rand()%1024);
            if(id<0)++rejections;else{++allocations;if(share)++shared;}}
        else a.release(rand()%EdramLayout::MaxSlots);
        check(a);
    }
    printf("PASS 100000 operations: %u allocations, %u shared, %u rejections; no illegal overlap\n",allocations,shared,rejections);
}
