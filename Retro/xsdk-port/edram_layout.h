#pragma once
#include <stdint.h>
#include <stddef.h>

// A first-fit allocator for the Xenos eDRAM tile address space. The caller
// obtains tiles_per_surface from xsdk_gpu_target_tiles(width,height).
// Render thread only. No GPU calls; released slots must be GPU-idle.
class EdramLayout {
public:
    enum { Capacity = 2048, MaxSlots = 32 };
    struct Slot { uint32_t color, depth, tiles; bool live; };
    EdramLayout() { for (unsigned i=0;i<MaxSlots;++i) slots_[i].live=false; }
    int acquire(uint32_t tiles) {
        if (!tiles || tiles>Capacity/2) return -1;
        int freeSlot=-1;
        for (unsigned i=0;i<MaxSlots;++i) if (!slots_[i].live) {freeSlot=int(i);break;}
        if(freeSlot<0) return -1;
        const uint32_t length=2*tiles;
        for(uint32_t start=0; start<=Capacity-length;) {
            uint32_t next=start;
            for(unsigned i=0;i<MaxSlots;++i) if(slots_[i].live) {
                const Slot &s=slots_[i];
                const uint32_t end=s.depth+s.tiles;
                if(start<end && s.color<start+length && end>next) next=end;
            }
            if(next==start) {
                Slot &s=slots_[freeSlot]; s.color=start; s.depth=start+tiles; s.tiles=tiles; s.live=true;
                return freeSlot;
            }
            start=next;
        }
        return -1; // Caller resolves/evicts an idle target; never overlaps a live one.
    }
    const Slot *get(int id) const { return id>=0 && id<MaxSlots && slots_[id].live ? &slots_[id] : 0; }
    bool release(int id) { if(!get(id))return false;slots_[id].live=false;return true; }
private:
    Slot slots_[MaxSlots];
};
