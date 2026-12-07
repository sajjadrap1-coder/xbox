#pragma once
#include <stdint.h>
#include <stddef.h>
// Render-thread-only allocator. Release only after the GPU is idle.
class EdramLayout {
public:
    enum { Capacity=2048, MaxSlots=32 };
    struct Slot { uint32_t color,depth,tiles; bool live; };
    EdramLayout(){for(unsigned i=0;i<MaxSlots;++i)slots_[i].live=false;}
    int acquire(uint32_t tiles,int share=-1){
        if(!tiles||tiles>Capacity/2||share< -1)return -1;
        const Slot *parent=share>=0?get(share):0;
        if(share>=0&&(!parent||parent->tiles!=tiles))return -1;
        int freeSlot=-1;
        for(unsigned i=0;i<MaxSlots;++i)if(!slots_[i].live){freeSlot=int(i);break;}
        if(freeSlot<0)return -1;
        const uint32_t length=parent?tiles:2*tiles;
        for(uint32_t start=0;start<=Capacity-length;){
            uint32_t next=start;
            for(unsigned i=0;i<MaxSlots;++i)if(slots_[i].live){
                const Slot &s=slots_[i];
                const uint32_t ranges[]={s.color,s.depth};
                for(unsigned j=0;j<2;++j){
                    const uint32_t end=ranges[j]+s.tiles;
                    if(start<end&&ranges[j]<start+length&&end>next)next=end;
                }
            }
            if(next==start){
                Slot &s=slots_[freeSlot];s.color=start;s.depth=parent?parent->depth:start+tiles;s.tiles=tiles;s.live=true;
                return freeSlot;
            }
            start=next;
        }
        return -1;
    }
    const Slot *get(int id)const{return id>=0&&id<MaxSlots&&slots_[id].live?&slots_[id]:0;}
    bool release(int id){if(!get(id))return false;slots_[id].live=false;return true;}
private:
    Slot slots_[MaxSlots];
};
