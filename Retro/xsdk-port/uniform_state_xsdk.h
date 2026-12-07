// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <map>
#include <string>
#include <vector>
namespace DX9 {
using NativeUniformValues=std::map<std::string,std::vector<float>>;
bool CollectGEUniforms(NativeUniformValues &vs,NativeUniformValues &ps);
}
