#include "edram_layout.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
static void check(const EdramLayout &a) {
    bool used[EdramLayout::Capacity]={false};
    for(int i=0;i<EdramLayout::MaxSlots;++i) {
        const EdramLayout::Slot *s=a.get(i);if(!s)continue;
        assert(s->depth==s->color+s->tiles);
        assert(s->depth+s->tiles<=EdramLayout::Capacity);
        for(unsigned j=s->color;j<s->depth+s->tiles;++j){assert(!used[j]);used[j]=true;}
    }
}
int main(){
    EdramLayout a; assert(a.acquire(0)==-1);assert(a.acquire(1025)==-1);
    // Illustrative 32-bit 1x-MSAA tile counts: 720p display + two PSP native targets.
    const int display=a.acquire(720),p1=a.acquire(102),p2=a.acquire(102);
    assert(display>=0&&p1>=0&&p2>=0);assert(a.acquire(102)==-1);check(a);
    assert(a.release(p1));assert(!a.release(p1));assert(a.acquire(102)==p1);check(a);
    unsigned allocations=0,rejections=0;
    for(unsigned n=0;n<100000;++n){
        if(rand()%2){int i=a.acquire(1+rand()%1024);if(i>=0)++allocations;else ++rejections;}
        else a.release(rand()%EdramLayout::MaxSlots);
        check(a);
    }
    printf("PASS: 100000 allocation/release operations; %u allocations, %u capacity rejections; no overlap\n",allocations,rejections);
}
