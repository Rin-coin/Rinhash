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
/* End-to-end RinHash with the native Argon2d stage substituted for the
   libargon2 stage: BLAKE3 -> rh_argon2d_native -> SHA3-256, compared
   against the committed legacy known-answer vectors. This does not
   change the public dispatch; it proves the native stage composes
   correctly end to end. */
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
        rh_blake3(input,80,first);
        if(!rh_argon2d_native(first,second) || !rh_sha3(second,out) ||
           memcmp(out,expected,32)!=0) {
            fprintf(stderr,"End-to-end native mismatch at vector %zu\n",count);
            status=1; break;
        }
    }
    if(ferror(f) || count!=771) status=1;
    fclose(f);
    if(!status) printf("Verified %zu end-to-end vectors via native Argon2d\n",count);
    return status;
}
