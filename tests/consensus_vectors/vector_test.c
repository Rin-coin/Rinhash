#include "rinhash.h"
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
int main(int argc,char **argv) {
    if(argc!=2 && argc!=3) return 2;
    rinhash_backend backend=RINHASH_BACKEND_CPU_SCALAR;
    if(argc==3) {
        if(strcmp(argv[2],"sse2")==0) backend=RINHASH_BACKEND_CPU_SSE2;
        else if(strcmp(argv[2],"avx2")==0) backend=RINHASH_BACKEND_CPU_AVX2;
        else if(strcmp(argv[2],"avx512")==0) backend=RINHASH_BACKEND_CPU_AVX512;
        else if(strcmp(argv[2],"neon")==0) backend=RINHASH_BACKEND_CPU_NEON;
        else return 2;
        if(!rinhash_backend_available(backend)) return 77;
    }
    FILE *f=fopen(argv[1],"rb");
    if(!f) { perror(argv[1]); return 2; }
    char line[228];
    size_t count=0;
    int status=0;
    uint8_t inputs[16*80],expected_all[16*32],outputs[16*32];
    size_t used=0;
    while(fgets(line,sizeof line,f)) {
        uint8_t *input=inputs+used*80,*expected=expected_all+used*32;
        ++count;
        size_t len=strlen(line);
        if((len!=226 && len!=227) || line[160]!=' ' ||
           (len==226 && line[225]!='\n') ||
           (len==227 && (line[225]!='\r' || line[226]!='\n')) ||
           !decode(line,80,input) || !decode(line+161,32,expected)) {
            fprintf(stderr,"Malformed vector %zu\n",count); status=1;break;
        }
        ++used;
        if(used==16) {
            if(rinhash_compute_batch(backend,inputs,used*80,used,outputs,used*32)!=RINHASH_OK ||
               memcmp(outputs,expected_all,used*32)!=0) {
                fprintf(stderr,"Digest mismatch in batch ending at %zu\n",count);status=1;break;
            }
            used=0;
        }
    }
    if(!status && used && (rinhash_compute_batch(backend,inputs,used*80,used,outputs,used*32)!=RINHASH_OK || memcmp(outputs,expected_all,used*32)!=0)) status=1;
    if(ferror(f) || count!=771) status=1;
    fclose(f);
    if(!status) printf("Verified %zu vectors\n",count);
    return status;
}
