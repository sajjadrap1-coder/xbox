// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <string>
namespace DX9 {
// Modernize the output semantics only. Vertex inputs retain POSITION and
// varying semantics stay unchanged; xost uses them for layout and linkage.
inline std::string NormalizeLegacyHLSL(const char *source,bool vertex) {
    std::string code(source);
    if(vertex){
        const auto output=code.find("gl_Position");
        if(output!=std::string::npos){
            const auto colon=code.find(':',output);
            const auto end=code.find(';',output);
            if(colon!=std::string::npos&&end!=std::string::npos&&colon<end){
                const auto token=code.find_first_not_of(" \t\r\n",colon+1);
                if(token!=std::string::npos&&token<end&&code.compare(token,8,"POSITION")==0&&
                   (token+8==end||code[token+8]==' '||code[token+8]=='\t'))
                    code.replace(token,8,"SV_Position");
            }
        }
    }else{
        const auto main=code.find("main(");
        if(main!=std::string::npos){
            const auto close=code.find(')',main);
            const auto colon=close==std::string::npos?close:code.find(':',close);
            const auto body=code.find('{',main);
            if(colon!=std::string::npos&&body!=std::string::npos&&colon<body){
                const auto token=code.find_first_not_of(" \t\r\n",colon+1);
                if(token!=std::string::npos&&token<body&&code.compare(token,5,"COLOR")==0&&
                   (token+5==body||code[token+5]==' '||code[token+5]=='\t'||code[token+5]=='\n'))
                    code.replace(token,5,"SV_Target0");
            }
        }
    }
    return code;
}
}
