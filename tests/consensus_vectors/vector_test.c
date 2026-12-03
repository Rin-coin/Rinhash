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
    if(argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb");
    if(!f) { perror(argv[1]); return 2; }
    char line[228];
    size_t count=0;
    int status=0;
    while(fgets(line,sizeof line,f)) {
        uint8_t input[80],expected[32],output[32];
        ++count;
        size_t len=strlen(line);
        if((len!=226 && len!=227) || line[160]!=' ' ||
           (len==226 && line[225]!='\n') ||
           (len==227 && (line[225]!='\r' || line[226]!='\n')) ||
           !decode(line,80,input) || !decode(line+161,32,expected)) {
            fprintf(stderr,"Malformed vector %zu\n",count); status=1;break;
        }
        if(rinhash_compute(input,sizeof input,output)!=RINHASH_OK ||
           memcmp(output,expected,sizeof output)!=0) {
            fprintf(stderr,"Digest mismatch at vector %zu\n",count);status=1;break;
        }
    }
    if(ferror(f) || count!=771) status=1;
    fclose(f);
    if(!status) printf("Verified %zu vectors\n",count);
    return status;
}
