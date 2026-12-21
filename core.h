#include <stdint.h>
#include <string.h>
#define POS 0x867936u
#define RVA 0x868536u
static const unsigned char sig[]={
0x48,0x8d,0x8b,0x80,0,0,0,0xba,0,8,0,0,0x41,0xb8,4,0,0,0,
0xe8,3,0x2e,0,0,0x4c,0x8d,0x4b,4,0x48,0x8b,0xd3,0x4c,0x8d,0x43,2,
0xb9,0,8,0,0,0xe8,0x6e,0xeb,0xff,0xff};
static uint32_t rd(const unsigned char*p){uint32_t v; memcpy(&v,p,4);return v;}
static int inspect(const unsigned char*b,size_t n){
 if(n<POS+sizeof sig || memcmp(b,"MZ",2))return 0;
 size_t h=rd(b+60);
 if(h>POS-264 || rd(b+h)!=0x4550 || (rd(b+h+4)&65535)!=0x8664 ||
 (rd(b+h+24)&65535)!=0x20b || rd(b+h+48)!=0x40000000 || rd(b+h+52)!=1)return 0;
 size_t k=rd(b+h+4)>>16,t=h+24+(rd(b+h+20)&65535);
 if(k>96 || t+k*40>POS)return 0;
 int found=0;
 for(size_t j=0;j<k;j++){
 const unsigned char*s=b+t+40*j;
 uint64_t a=rd(s+12),len=rd(s+16),off=rd(s+20);
 if(a<=RVA && a+len>=RVA+sizeof sig){
 if(off+RVA-a!=POS || off+len>n || !(rd(s+36)&0x20000000))return 0;
 found++;
 }}
 if(found!=1)return 0;
 unsigned char m=b[POS+9];
 if(m!=8 && m!=16)return 0;
 for(size_t i=0;i<sizeof sig;i++)if(b[POS+i]!=((i==9||i==36)?m:sig[i]))return 0;
 return m*256;
}
static void change(unsigned char*b,int size){b[POS+9]=b[POS+36]=(unsigned char)(size/256);}
