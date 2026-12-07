// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "xsdk/present.h"
namespace DX9 {
// xSDK owns the display; caller must check errors and reapply GE state on each bind.
bool DirectxInit(void *unused=nullptr);
bool BeginFrame();
bool EndFrame();
bool SwapBuffers();
bool DirectxShutdown();
void GetOutputSize(uint32_t *width,uint32_t *height);
}
