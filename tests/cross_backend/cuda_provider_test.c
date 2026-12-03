#include "rinhash.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
#define N 771
static uint8_t input[N*80],expected[N*32],actual[N*32+16];
static int nibble(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
static int decode(const char *s,size_t n,uint8_t *out){
    for(size_t i=0;i<n;i++){int a=nibble(s[2*i]),b=nibble(s[2*i+1]);if(a<0||b<0)return 0;out[i]=(uint8_t)(a*16+b);}
    return 1;
}
int main(int argc,char **argv){
    CHECK(argc==2);
    uint32_t devices=0;
    rinhash_status s=rinhash_gpu_device_count(RINHASH_BACKEND_CUDA,&devices);
    if(s==RINHASH_OK&&!devices){puts("No CUDA device");return 77;}
    CHECK(s==RINHASH_OK);
    CHECK(rinhash_backend_available(RINHASH_BACKEND_CUDA));
    FILE *f=fopen(argv[1],"rb");CHECK(f);
    char line[228];size_t count=0;
    while(fgets(line,sizeof line,f)){
        size_t len=strlen(line);
        CHECK(count<N&&(len==226||len==227)&&line[160]==' ');
        CHECK((len==226&&line[225]=='\n')||(len==227&&line[225]=='\r'&&line[226]=='\n'));
        CHECK(decode(line,80,input+count*80)&&decode(line+161,32,expected+count*32));
        count++;
    }
    CHECK(!ferror(f)&&count==N);fclose(f);
    for(uint32_t d=0;d<devices;d++){
        rinhash_gpu_device_info info;
        CHECK(rinhash_gpu_get_device_info(RINHASH_BACKEND_CUDA,d,&info)==RINHASH_OK);
        CHECK(info.index==d&&info.reserved==0&&info.name[127]==0);
        memset(actual,0xa5,sizeof actual);
        CHECK(rinhash_compute_batch_gpu(RINHASH_BACKEND_CUDA,d,input,sizeof input,N,actual,sizeof actual)==RINHASH_OK);
        CHECK(memcmp(actual,expected,sizeof expected)==0);
        for(size_t i=sizeof expected;i<sizeof actual;i++)CHECK(actual[i]==0xa5);
        CHECK(rinhash_compute_batch_gpu(RINHASH_BACKEND_CUDA,d,NULL,0,0,NULL,0)==RINHASH_OK);
        printf("CUDA device %u (%s): 771 legacy vectors matched\n",d,info.name);
        const uint32_t widths[]={1,4,8,16,32,16,16,16,16,16},blocks[]={32,64,128,256};
        const char *names[]={"shared","shuffle","shuffle_v2","swizzle","direct","swizzle_direct"};
        unsigned shared16_tested=0,swizzle16_tested=0;
        for(size_t w=0;w<sizeof widths/sizeof widths[0];w++){
            rinhash_gpu_permutation perm=w<5?RINHASH_GPU_PERMUTATION_SHARED:(rinhash_gpu_permutation)(w-4);
            unsigned tested=0;
            for(size_t j=0;j<4;j++){
                rinhash_gpu_session *session=NULL;
                s=rinhash_gpu_session_create_kernel(RINHASH_BACKEND_CUDA,d,N,257,blocks[j],widths[w],perm,&session);
                if(s==RINHASH_UNSUPPORTED_BACKEND){CHECK(session==NULL);continue;}
                CHECK(s==RINHASH_OK);
                memset(actual,0xa5,sizeof actual);
                CHECK(rinhash_gpu_session_compute(session,input,sizeof input,N,actual,sizeof actual)==RINHASH_OK);
                CHECK(memcmp(actual,expected,sizeof expected)==0);
                for(size_t i=sizeof expected;i<sizeof actual;i++)CHECK(actual[i]==0xa5);
                rinhash_gpu_session_info resources;
                CHECK(rinhash_gpu_session_get_info(session,&resources)==RINHASH_OK);
                CHECK(resources.threads_per_block==blocks[j]&&resources.tile_capacity>0);
                rinhash_gpu_profile profile;
                memset(actual,0xa5,sizeof actual);
                CHECK(rinhash_gpu_session_compute_profiled(session,input,sizeof input,N,actual,sizeof actual,&profile)==RINHASH_OK);
                CHECK(memcmp(actual,expected,sizeof expected)==0&&profile.hashes==N);
                CHECK(profile.tiles==(N+resources.tile_capacity-1)/resources.tile_capacity);
                for(size_t i=sizeof expected;i<sizeof actual;i++)CHECK(actual[i]==0xa5);
                CHECK(rinhash_gpu_session_destroy(session)==RINHASH_OK);
                tested++;
                printf("CUDA device %u width %u block %u permutation %s: 771 legacy vectors matched (normal/profile)\n",d,widths[w],blocks[j],names[perm]);
            }
            if(widths[w]==16&&perm==RINHASH_GPU_PERMUTATION_SHARED)shared16_tested=tested;
            if(perm==RINHASH_GPU_PERMUTATION_SWIZZLE16)swizzle16_tested=tested;
            if(perm==RINHASH_GPU_PERMUTATION_DIRECT16&&shared16_tested)CHECK(tested>0);
            if(perm==RINHASH_GPU_PERMUTATION_SWIZZLE_DIRECT16&&swizzle16_tested)CHECK(tested>0);
            if(!tested)printf("CUDA device %u width %u permutation %s: no eligible geometry\n",d,widths[w],names[perm]);
        }
    }
    rinhash_gpu_session *invalid=NULL;
    CHECK(rinhash_gpu_session_create_kernel(RINHASH_BACKEND_CUDA,0,N,257,128,8,RINHASH_GPU_PERMUTATION_SHUFFLE16,&invalid)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_gpu_session_create_kernel(RINHASH_BACKEND_CUDA,0,N,257,128,16,(rinhash_gpu_permutation)99,&invalid)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_gpu_session_create_kernel(RINHASH_BACKEND_CUDA,0,N,257,128,8,RINHASH_GPU_PERMUTATION_SHUFFLE16_V2,&invalid)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_gpu_session_create_kernel(RINHASH_BACKEND_CUDA,0,N,257,128,32,RINHASH_GPU_PERMUTATION_SWIZZLE16,&invalid)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_gpu_session_create_kernel(RINHASH_BACKEND_CUDA,0,N,257,128,8,RINHASH_GPU_PERMUTATION_DIRECT16,&invalid)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_gpu_session_create_kernel(RINHASH_BACKEND_CUDA,0,N,257,128,32,RINHASH_GPU_PERMUTATION_SWIZZLE_DIRECT16,&invalid)==RINHASH_INVALID_ARGUMENT);
    CHECK(invalid==NULL);
    CHECK(rinhash_compute_batch(RINHASH_BACKEND_CUDA,input,sizeof input,33,actual,sizeof actual)==RINHASH_OK);
    CHECK(memcmp(actual,expected,33*32)==0);
    memset(actual,0xa5,sizeof actual);
    CHECK(rinhash_compute_batch_gpu(RINHASH_BACKEND_CUDA,devices,input,sizeof input,1,actual,sizeof actual)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_compute_batch_gpu(RINHASH_BACKEND_CUDA,0,input,79,1,actual,sizeof actual)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_compute_batch_gpu(RINHASH_BACKEND_CUDA,0,input,sizeof input,1,input+1,32)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_compute_batch_parallel(RINHASH_BACKEND_CUDA,input,sizeof input,1,actual,sizeof actual,2)==RINHASH_UNSUPPORTED_BACKEND);
    for(size_t i=0;i<sizeof actual;i++)CHECK(actual[i]==0xa5);
    return 0;
}
