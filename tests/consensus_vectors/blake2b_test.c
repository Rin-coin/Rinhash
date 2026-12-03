#include "internal.h"
#include <string.h>
#include <stdio.h>
static int match(const uint8_t *p,size_t n,const char *hex){
 static const char d[]="0123456789abcdef";
 for(size_t i=0;i<n;i++)if(d[p[i]>>4]!=hex[2*i]||d[p[i]&15]!=hex[2*i+1])return 0;
 return 1;
}
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
int main(void){
 uint8_t out[1024],input[256],prefixed[260],tmp[64],expected[1024];
 CHECK(rh_blake2b(NULL,0,out,64));
 CHECK(match(out,64,"786a02f742015903c6c6fd852552d272912f4740e15847618a86e217f71f5419d25e1031afee585313896444934eb04b903a685b1448b755d56f701afe9be2ce"));
 CHECK(rh_blake2b((const uint8_t*)"abc",3,out,64));
 CHECK(match(out,64,"ba80a53f981c4d0d6a2797b69f12f6e94c212f14685ac4b74b12bb6fdbffa2d17d87c5392aab792dc252d5de4533cc9518d38aa8dbf1925ab92386edd4009923"));
 for(size_t i=0;i<sizeof input;i++)input[i]=(uint8_t)i;
 const size_t lengths[]={1,32,64,65,96,97,1024};
 for(size_t j=0;j<sizeof lengths/sizeof lengths[0];j++){
  size_t n=lengths[j];for(unsigned i=0;i<4;i++)prefixed[i]=(uint8_t)((uint32_t)n>>(8*i));
  memcpy(prefixed+4,input,sizeof input);
  CHECK(rh_argon_hprime(input,sizeof input,out,n));
  if(n<=64)CHECK(rh_blake2b(prefixed,sizeof prefixed,expected,n));
  else{
   CHECK(rh_blake2b(prefixed,sizeof prefixed,tmp,64));
   size_t offset=0,remaining=n;
   while(remaining>64){memcpy(expected+offset,tmp,32);offset+=32;remaining-=32;if(remaining>64)CHECK(rh_blake2b(tmp,64,tmp,64));}
   CHECK(rh_blake2b(tmp,64,expected+offset,remaining));
  }
  CHECK(memcmp(out,expected,n)==0);
 }
 CHECK(!rh_blake2b(NULL,1,out,64));CHECK(!rh_blake2b(input,1,out,65));
 CHECK(!rh_argon_hprime(input,1,out,0));return 0;
}
