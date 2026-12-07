// SPDX-License-Identifier: GPL-2.0-or-later
#include "xsdk/xsc.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
int main(int argc,char **argv){
    if(argc!=2)return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    if(fseek(f,0,SEEK_END)){fclose(f);return 2;}
    long n=ftell(f);rewind(f);
    if(n<=0||n%4||n>4*1024*1024){fclose(f);return 2;}
    uint32_t *words=malloc((size_t)n);if(!words){fclose(f);return 2;}
    if(fread(words,1,n,f)!=(size_t)n){free(words);fclose(f);return 2;}
    fclose(f);
    XsdkXscOptions opt;xsdk_xsc_default_options(&opt);opt.optimize=true;
    XsdkXscShader s={0};
    XsdkXscStatus status=xsdk_xsc_compile(words,n/4,&opt,&s);
    printf("status=%d bytes=%zu resources=%zu needs=%zu message=%s\n",(int)status,s.container_bytes,s.resource_count,s.need_count,s.message);
    for(size_t i=0;i<s.resource_count;i++){
        XsdkXscResource *r=&s.resources[i];
        printf("resource kind=%d set=%u binding=%u reg=%u regs=%u\n",(int)r->kind,r->set,r->binding,r->reg,r->regs);
    }
    xsdk_xsc_free(&s);free(words);return status==XSDK_XSC_OK?0:1;
}
