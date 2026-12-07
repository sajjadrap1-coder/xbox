// SPDX-License-Identifier: GPL-2.0-or-later
#include "global_xsdk.h"
#include "fbo_xsdk.h"
#include "xsdk/gpu.h"
namespace DX9 {
enum class Phase { Closed, Idle, Drawing, Resolved, Failed };
static Phase phase=Phase::Closed;
static uint32_t width=0,height=0,front=0;
bool DirectxInit(void *unused){
    (void)unused;
    if(phase!=Phase::Closed)return phase==Phase::Idle;
    if(!NT_SUCCESS(xsdk_gpu_open()))return false;
    if(!NT_SUCCESS(xsdk_present_open(XSDK_DISPLAY_720P,2,1,&width,&height))){
        xsdk_gpu_close();return false;
    }
    if(!fbo_init(width,height)){
        xsdk_present_close();xsdk_gpu_close();return false;
    }
    phase=Phase::Idle;return true;
}
bool BeginFrame(){
    if(phase!=Phase::Idle)return false;
    if(!NT_SUCCESS(xsdk_present_begin(&front,5000))){phase=Phase::Failed;return false;}
    if(!fbo_unbind()){phase=Phase::Failed;return false;}
    phase=Phase::Drawing;return true;
}
bool EndFrame(){
    if(phase!=Phase::Drawing)return false;
    if(!fbo_present_to(front)){phase=Phase::Failed;return false;}
    phase=Phase::Resolved;return true;
}
bool SwapBuffers(){
    if(phase!=Phase::Resolved)return false;
    xsdk_present_end();front=0;phase=Phase::Idle;return true;
}
bool DirectxShutdown(){
    if(phase==Phase::Closed)return true;
    if(phase!=Phase::Idle)return false;
    if(!fbo_shutdown())return false;
    xsdk_present_close();
    const NTSTATUS st=xsdk_gpu_close();
    phase=Phase::Closed;width=height=front=0;return NT_SUCCESS(st);
}
void GetOutputSize(uint32_t *w,uint32_t *h){if(w)*w=width;if(h)*h=height;}
}
