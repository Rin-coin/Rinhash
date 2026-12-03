/* Unkeyed BLAKE3, specialized for a single 80-byte message and 32-byte output. */
#include "internal.h"
#include <string.h>
static const uint32_t iv[8]={0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
static const unsigned perm[16]={2,6,3,10,7,0,4,13,1,11,12,5,9,14,15,8};
static uint32_t load32(const uint8_t *p){
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static uint32_t ror(uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));}
static void g(uint32_t s[16],unsigned a,unsigned b,unsigned c,unsigned d,uint32_t x,uint32_t y){
    s[a]+=s[b]+x;s[d]=ror(s[d]^s[a],16);
    s[c]+=s[d];s[b]=ror(s[b]^s[c],12);
    s[a]+=s[b]+y;s[d]=ror(s[d]^s[a],8);
    s[c]+=s[d];s[b]=ror(s[b]^s[c],7);
}
static void compress(uint32_t cv[8],uint32_t m[16],uint32_t len,uint32_t flags){
    uint32_t s[16],next[16];
    memcpy(s,cv,8*sizeof(uint32_t));memcpy(s+8,iv,4*sizeof(uint32_t));
    s[12]=s[13]=0;s[14]=len;s[15]=flags;
    for(unsigned r=0;r<7;r++){
        g(s,0,4,8,12,m[0],m[1]);g(s,1,5,9,13,m[2],m[3]);
        g(s,2,6,10,14,m[4],m[5]);g(s,3,7,11,15,m[6],m[7]);
        g(s,0,5,10,15,m[8],m[9]);g(s,1,6,11,12,m[10],m[11]);
        g(s,2,7,8,13,m[12],m[13]);g(s,3,4,9,14,m[14],m[15]);
        if(r!=6){for(unsigned i=0;i<16;i++)next[i]=m[perm[i]];memcpy(m,next,sizeof next);}
    }
    for(unsigned i=0;i<8;i++)cv[i]=s[i]^s[i+8];
}
int rh_blake3_native80(const uint8_t input[80],uint8_t out[32]){
    if(!input||!out)return 0;
    uint32_t cv[8],m[16];
    memcpy(cv,iv,sizeof cv);
    for(unsigned i=0;i<16;i++)m[i]=load32(input+4*i);
    compress(cv,m,64,1); /* CHUNK_START */
    memset(m,0,sizeof m);
    for(unsigned i=0;i<4;i++)m[i]=load32(input+64+4*i);
    compress(cv,m,16,2|8); /* CHUNK_END | ROOT, output counter zero */
    for(unsigned i=0;i<32;i++)out[i]=(uint8_t)(cv[i/4]>>(8*(i%4)));
    return 1;
}
