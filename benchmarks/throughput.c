/* End-to-end synchronous public API benchmark, not a device-kernel timer. */
#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#include "rinhash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <inttypes.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif
static double now(void){
#ifdef _WIN32
    LARGE_INTEGER t,f;
    if(!QueryPerformanceFrequency(&f)||!QueryPerformanceCounter(&t))return -1;
    return (double)t.QuadPart/(double)f.QuadPart;
#else
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)!=0)return -1;
    return (double)t.tv_sec+(double)t.tv_nsec/1e9;
#endif
}
static const char *names[]={"auto","scalar","sse2","avx2","avx512","neon","cuda","hip","opencl","vulkan","metal"};
static const char *perms[]={"shared","shuffle","shuffle_v2","swizzle","direct","swizzle_direct"};
static int parse(const char *s,size_t max,size_t *out){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(*p<'0'||*p>'9')return 0;
    char *end;errno=0;
    uintmax_t n=strtoumax(s,&end,10);
    if(errno||*end||n>max)return 0;
    *out=(size_t)n;return 1;
}
static int cmp(const void *a,const void *b){
    double x=*(const double*)a,y=*(const double*)b;
    return (x>y)-(x<y);
}
static rinhash_status run(rinhash_backend b,unsigned workers,uint32_t device,const uint8_t *in,size_t n,uint8_t *out,rinhash_gpu_session *session,rinhash_gpu_profile *profile){
    if(profile)return rinhash_gpu_session_compute_profiled(session,in,n*80,n,out,n*32,profile);
    if(session)return rinhash_gpu_session_compute(session,in,n*80,n,out,n*32);
    if(b>=RINHASH_BACKEND_CUDA)return rinhash_compute_batch_gpu(b,device,in,n*80,n,out,n*32);
    return rinhash_compute_batch_parallel(b,in,n*80,n,out,n*32,workers);
}
int main(int argc,char **argv){
    if(argc<2||argc>11){
        fprintf(stderr,"Usage: %s BACKEND [BATCH=4096] [ROUNDS=5] [WORKERS=1] [DEVICE=0] [MODE=oneshot|session|profile|tune|tune16|tunedirect] [TILE=0] [BLOCK=0] [WIDTH=1] [PERM=shared|shuffle|shuffle_v2|swizzle|direct|swizzle_direct]\n",argv[0]);return 2;
    }
    int b=-1;for(unsigned i=0;i<sizeof names/sizeof names[0];i++)if(!strcmp(argv[1],names[i]))b=(int)i;
    size_t n=4096,rounds=5,workers=1,device=0,tile=0,block=0,width=1;
    int selected_perm=0;
    if(argc>10){
        selected_perm=-1;
        for(unsigned i=0;i<sizeof perms/sizeof perms[0];i++)if(!strcmp(argv[10],perms[i]))selected_perm=(int)i;
    }
    int shuffle=selected_perm==1||selected_perm==2;
    int focus_direct=argc>6&&!strcmp(argv[6],"tunedirect");
    int focus16=focus_direct||(argc>6&&!strcmp(argv[6],"tune16"));
    int tuning=focus16||(argc>6&&!strcmp(argv[6],"tune"));
    int profiling=argc>6&&!strcmp(argv[6],"profile");
    int persistent=tuning||profiling||(argc>6&&!strcmp(argv[6],"session"));
    if(b<0||(argc>2&&!parse(argv[2],1048576,&n))||(argc>3&&!parse(argv[3],1000,&rounds))||
       (argc>4&&!parse(argv[4],256,&workers))||(argc>5&&!parse(argv[5],UINT32_MAX,&device))||
       (argc>6&&!persistent&&strcmp(argv[6],"oneshot"))||(argc>7&&!parse(argv[7],65536,&tile))||
       (argc>8&&!parse(argv[8],256,&block))||(block&&block!=32&&block!=64&&block!=128&&block!=256)||(argc>9&&!parse(argv[9],32,&width))||(width!=1&&width!=4&&width!=8&&width!=16&&width!=32)||(selected_perm<0)||(selected_perm!=0&&width!=16)||(tuning&&(tile||block||argc>9||rounds<3||rounds>20||n>65536))||
       (persistent&&b!=RINHASH_BACKEND_CUDA)||(!persistent&&(tile||block||width!=1||argc>10))||!n||!rounds||!workers||(b>=RINHASH_BACKEND_CUDA&&workers!=1)||(b<RINHASH_BACKEND_CUDA&&device)){
        fputs("Invalid benchmark arguments\n",stderr);return 2;
    }
    uint8_t *in=malloc(n*80),*out=malloc(n*32),*expected=malloc(n*32);
    double *samples=malloc(rounds*sizeof *samples);
    int rc=1;
    rinhash_gpu_session *session=NULL;
    double setup=0;
    rinhash_gpu_profile profile={0},sum={0};
    rinhash_gpu_session_info resources={0};
    if(!in||!out||!expected||!samples){fputs("Host allocation failed\n",stderr);goto done;}
    uint32_t s=UINT32_C(0x72696e31);
    for(size_t i=0;i<n*80;i++){s^=s<<13;s^=s>>17;s^=s<<5;in[i]=(uint8_t)s;}
    /* Compute the full reference batch outside the timed region. */
    if(rinhash_compute_batch(RINHASH_BACKEND_CPU_SCALAR,in,n*80,n,expected,n*32)!=RINHASH_OK){
        fputs("CPU reference failed\n",stderr);goto done;
    }
    if(tuning){
        /* Bound search to 380 candidates. Measure identical full requests;
         * verify warmup and every timed digest against the scalar reference.
         * Fail closed on unexpected device/cleanup errors or mismatch. */
        const size_t tiles[]={2048,4096,6144,7168,8192,12288,16384,24576,32768,49152,65536};
        const uint32_t blocks[]={32,64,128,256};
        double best=0;
        uint64_t best_tile=0;
        uint32_t best_block=0,best_width=0;
        rinhash_gpu_permutation best_perm=RINHASH_GPU_PERMUTATION_SHARED;
        const uint32_t widths[]={1,4,8,16,32,16,16,16,16,16};
        for(size_t w=0;w<sizeof widths/sizeof widths[0];w++){
        if(focus16&&widths[w]!=16)continue;
        rinhash_gpu_permutation perm=w<5?RINHASH_GPU_PERMUTATION_SHARED:(rinhash_gpu_permutation)(w-4);
        if(focus_direct&&(perm==RINHASH_GPU_PERMUTATION_SHUFFLE16||perm==RINHASH_GPU_PERMUTATION_SHUFFLE16_V2))continue;
        size_t tile_count=widths[w]>=16?sizeof tiles/sizeof tiles[0]:6;
        for(size_t t=0;t<tile_count;t++){
            if(t&&tiles[t-1]>=n)break;
            for(size_t j=0;j<sizeof blocks/sizeof blocks[0];j++){
                rinhash_status st=rinhash_gpu_session_create_kernel((rinhash_backend)b,(uint32_t)device,n,tiles[t],blocks[j],widths[w],perm,&session);
                if(st==RINHASH_UNSUPPORTED_BACKEND||st==RINHASH_OUT_OF_MEMORY){
                    printf("candidate tile=%zu block=%u width=%u permutation=%s skipped_status=%d\n",tiles[t],blocks[j],widths[w],perms[perm],(int)st);continue;
                }
                if(st!=RINHASH_OK){fprintf(stderr,"Candidate setup failed: %d\n",(int)st);goto done;}
                if(rinhash_gpu_session_get_info(session,&resources)!=RINHASH_OK)goto done;
                if(run((rinhash_backend)b,1,(uint32_t)device,in,n,out,session,NULL)!=RINHASH_OK||memcmp(out,expected,n*32)){
                    fputs("Candidate warmup verification failed\n",stderr);goto done;
                }
                for(size_t i=0;i<rounds;i++){
                    double a=now();
                    st=run((rinhash_backend)b,1,(uint32_t)device,in,n,out,session,NULL);
                    double z=now();
                    if(st!=RINHASH_OK||a<0||z<=a||memcmp(out,expected,n*32)){
                        fputs("Candidate timing or verification failed\n",stderr);goto done;
                    }
                    samples[i]=z-a;
                }
                qsort(samples,rounds,sizeof *samples,cmp);
                double med=rounds%2?samples[rounds/2]:(samples[rounds/2-1]+samples[rounds/2])/2;
                double rate=n/med;
                printf("candidate requested_tile=%zu actual_tile=%" PRIu64 " block=%u width=%u permutation=%s median_Hs=%.3f registers_per_thread=%u local_bytes_per_thread=%" PRIu64 " predicted_active_blocks_per_sm=%u dynamic_shared_bytes=%zu device_buffer_bytes=%" PRIu64 "\n",tiles[t],resources.tile_capacity,blocks[j],widths[w],perms[perm],rate,resources.registers_per_thread,resources.local_bytes_per_thread,resources.active_blocks_per_sm,(widths[w]==1||perm==RINHASH_GPU_PERMUTATION_SHUFFLE16||perm==RINHASH_GPU_PERMUTATION_SHUFFLE16_V2)?(size_t)0:(size_t)blocks[j]/widths[w]*1024,resources.device_buffer_bytes);
                fflush(stdout);
                st=rinhash_gpu_session_destroy(session);session=NULL;
                if(st!=RINHASH_OK)goto done;
                if(rate>best){best=rate;best_tile=resources.tile_capacity;best_block=blocks[j];best_width=widths[w];best_perm=perm;}
            }
        }
        }
        if(!best){fputs("No verified tuning candidate\n",stderr);goto done;}
        printf("recommended_tile=%" PRIu64 " recommended_block=%u recommended_width=%u recommended_permutation=%s median_hashes_per_second=%.3f\n",best_tile,best_block,best_width,perms[best_perm],best);
        rc=0;goto done;
    }
    if(persistent){
        double a=now();
        rinhash_status st=rinhash_gpu_session_create_kernel((rinhash_backend)b,(uint32_t)device,n,tile,(uint32_t)block,(uint32_t)width,(rinhash_gpu_permutation)selected_perm,&session);
        double z=now();
        if(st!=RINHASH_OK||a<0||z<a){fprintf(stderr,"Session setup failed: %d\n",(int)st);goto done;}
        setup=z-a;
        if(rinhash_gpu_session_get_info(session,&resources)!=RINHASH_OK){fputs("Session resource query failed\n",stderr);goto done;}
    }
    double start=now();
    rinhash_status status=run((rinhash_backend)b,(unsigned)workers,(uint32_t)device,in,n,out,session,profiling?&profile:NULL);
    double end=now();
    if(status!=RINHASH_OK){fprintf(stderr,"First call failed: %d\n",(int)status);goto done;}
    if(start<0||end<=start||memcmp(out,expected,n*32)){fputs("First call timing or digest verification failed\n",stderr);goto done;}
    double first=end-start,total=0;
    for(size_t i=0;i<rounds;i++){
        start=now();
        status=run((rinhash_backend)b,(unsigned)workers,(uint32_t)device,in,n,out,session,profiling?&profile:NULL);
        end=now();
        if(status!=RINHASH_OK||start<0||end<=start||memcmp(out,expected,n*32)){
            fprintf(stderr,"Round %zu failed (status %d)\n",i+1,(int)status);goto done;
        }
        samples[i]=end-start;total+=samples[i];
        if(profiling){sum.h2d_ms+=profile.h2d_ms;sum.kernel_ms+=profile.kernel_ms;sum.d2h_ms+=profile.d2h_ms;sum.clear_ms+=profile.clear_ms;sum.tiles+=profile.tiles;}
    }
    qsort(samples,rounds,sizeof *samples,cmp);
    double median=rounds%2?samples[rounds/2]:(samples[rounds/2-1]+samples[rounds/2])/2;
    printf("backend=%s batch=%zu rounds=%zu workers=%zu device=%zu\n",names[b],n,rounds,workers,device);
    printf("mode=%s requested_tile=%zu setup_ms=%.3f\n",profiling?"profile":persistent?"session":"oneshot",tile,setup*1000);
    if(persistent){
        printf("width=%zu permutation=%s dynamic_shared_bytes=%zu\n",width,perms[selected_perm],(width==1||shuffle)?0:(size_t)resources.threads_per_block/width*1024);
        printf("actual_tile=%" PRIu64 " device_buffer_bytes=%" PRIu64 " threads_per_block=%u registers_per_thread=%u local_bytes_per_thread=%" PRIu64 " static_shared_bytes=%" PRIu64 "\n",resources.tile_capacity,resources.device_buffer_bytes,resources.threads_per_block,resources.registers_per_thread,resources.local_bytes_per_thread,resources.static_shared_bytes_per_block);
        printf("sm_count=%u predicted_active_blocks_per_sm=%u max_threads_per_sm=%u\n",resources.multiprocessors,resources.active_blocks_per_sm,resources.max_threads_per_sm);
    }
    if(profiling){
        printf("profile_mean_h2d_ms=%.3f profile_mean_kernel_ms=%.3f profile_mean_d2h_ms=%.3f profile_mean_clear_ms=%.3f mean_tiles=%.2f\n",sum.h2d_ms/rounds,sum.kernel_ms/rounds,sum.d2h_ms/rounds,sum.clear_ms/rounds,(double)sum.tiles/rounds);
        printf("profile_kernel_hashes_per_second=%.3f\n",sum.kernel_ms>0?(double)n*rounds*1000/sum.kernel_ms:0);
    }
    if(b==RINHASH_BACKEND_AUTO)printf("resolved_cpu=%s\n",names[rinhash_cpu_preferred_backend()]);
    if(b>=RINHASH_BACKEND_CUDA){
        rinhash_gpu_device_info info;
        if(rinhash_gpu_get_device_info((rinhash_backend)b,(uint32_t)device,&info)==RINHASH_OK)
            printf("gpu=%s total_memory_bytes=%" PRIu64 "\n",info.name,info.total_memory_bytes);
    }
    printf("first_call_ms=%.3f\nmedian_batch_ms=%.3f\nmin_batch_ms=%.3f\nmax_batch_ms=%.3f\n",first*1000,median*1000,samples[0]*1000,samples[rounds-1]*1000);
    printf("median_hashes_per_second=%.3f\naggregate_hashes_per_second=%.3f\nverified_hashes=%" PRIuMAX "\n",
        (double)n/median,(double)n*(double)rounds/total,(uintmax_t)n*(rounds+1));
    rc=0;
done:
    if(rinhash_gpu_session_destroy(session)!=RINHASH_OK){fputs("Session cleanup failed\n",stderr);rc=1;}
    free(samples);free(expected);free(out);free(in);return rc;
}
