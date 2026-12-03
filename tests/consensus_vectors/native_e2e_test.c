#include "internal.h"
#include <stdio.h>
#include <string.h>
static int nibble(char c) {
    if (c >= '0' && c <= '9') return c-'0';
    if (c >= 'a' && c <= 'f') return c-'a'+10;
    return -1;
}
static int decode(const char *s, size_t n, uint8_t *out) {
    for(size_t i=0;i<n;i++) {
        int hi=nibble(s[2*i]),lo=nibble(s[2*i+1]);
        if(hi<0 || lo<0) return 0;
        out[i]=(uint8_t)((hi<<4)|lo);
    }
    return 1;
}
/* Fully native scalar pipeline compared to legacy consensus vectors. */
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb");
    if(!f) { perror(argv[1]); return 2; }
    char line[228];
    size_t count=0;
    int status=0;
    while(fgets(line,sizeof line,f)) {
        uint8_t input[80],expected[32],first[32],second[32],out[32];
        ++count;
        size_t len=strlen(line);
        if((len!=226 && len!=227) || line[160]!=' ' ||
           !decode(line,80,input) || !decode(line+161,32,expected)) {
            fprintf(stderr,"Malformed vector %zu\n",count); status=1; break;
        }
        if(!rh_blake3_native80(input,first) || !rh_argon2d_native_with_permute(first,second,rh_argon_permute_scalar) || !rh_sha3_native(second,out) ||
           memcmp(out,expected,32)!=0) {
            fprintf(stderr,"End-to-end native mismatch at vector %zu\n",count);
            status=1; break;
        }
    }
    if(ferror(f) || count!=771) status=1;
    fclose(f);
    if(!status) printf("Verified %zu end-to-end vectors via fully native scalar stages\n",count);
    return status;
}
