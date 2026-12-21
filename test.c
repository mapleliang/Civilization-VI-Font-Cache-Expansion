#include "core.h"
#include <assert.h>
static unsigned char b[POS+256],copy[sizeof b];
#define put(i,v) memcpy(b+(i),&(uint32_t){v},4)
int main(void){
 memcpy(b,"MZ",2);put(60,128);put(128,0x4550);put(132,0x18664);put(148,240);put(152,0x20b);put(176,0x40000000);put(180,1);
 put(404,4096);put(408,sizeof b-1024);put(412,1024);put(428,0x60000020);
 memcpy(b+POS,sig,sizeof sig);memcpy(copy,b,sizeof b);
 assert(POS+9==8812863 && POS+36==8812890);
 assert(inspect(b,sizeof b)==2048);change(b,4096);assert(inspect(b,sizeof b)==4096);
 change(b,2048);assert(!memcmp(copy,b,sizeof b));
 for(int i=0;i<44;i++){b[POS+i]^=1;assert(!inspect(b,sizeof b));b[POS+i]^=1;}
 b[POS+9]=16;assert(!inspect(b,sizeof b));change(b,2048);
 assert(!inspect(b,POS+43));put(412,1025);assert(!inspect(b,sizeof b));put(412,1024);
 put(428,0);assert(!inspect(b,sizeof b));put(60,0xffffffff);assert(!inspect(b,sizeof b));
}
