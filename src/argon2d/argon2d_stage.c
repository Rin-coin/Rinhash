#include "internal.h"
#ifdef RINHASH_HAVE_LIBARGON2
#include <argon2.h>
#endif
#include <stdlib.h>
#include <string.h>
#if defined(_MSC_VER)
#define RH_TLS __declspec(thread)
#else
#define RH_TLS _Thread_local
#endif
static RH_TLS rh_argon_workspace *active;
void rh_argon_workspace_begin(rh_argon_workspace *ws) {
    ws->memory=NULL; ws->capacity=0; ws->leased=0;
    ws->previous=active; active=ws;
}
void rh_argon_workspace_end(rh_argon_workspace *ws) {
    active=ws->previous;
    if(ws->memory) rh_secure_zero(ws->memory,ws->capacity);
    free(ws->memory); ws->memory=NULL; ws->capacity=0; ws->leased=0; ws->previous=NULL;
}
static int acquire(uint8_t **memory,size_t bytes) {
    if(!active || active->leased || !memory || !bytes) return -1;
    if(active->capacity<bytes) {
        /* Allocate first, preserving the old workspace if allocation fails. */
        uint8_t *p=malloc(bytes);
        if(!p) return -1;
        if(active->memory) rh_secure_zero(active->memory,active->capacity);
        free(active->memory);
        active->memory=p; active->capacity=bytes;
    }
    *memory=active->memory; active->leased=1;
    return 0;
}
static void release(uint8_t *memory,size_t bytes) {
    (void)bytes;
    if(active && memory==active->memory) {
        rh_secure_zero(memory,active->capacity);
        active->leased=0;
    }
}
/* Native allocation uses the same thread-local scope as libargon2. */
uint8_t *rh_argon_scratch_acquire(size_t bytes) {
    uint8_t *p=NULL;
    if(!active) return malloc(bytes);
    return acquire(&p,bytes)==0?p:NULL;
}
void rh_argon_scratch_release(uint8_t *p,size_t bytes) {
    if(!p) return;
    if(active && active->memory==p) release(p,bytes);
    else {rh_secure_zero(p,bytes);free(p);}
}
int rh_argon2d_oracle_available(void) {
#ifdef RINHASH_HAVE_LIBARGON2
    return 1;
#else
    return 0;
#endif
}
int rh_argon2d_oracle(const uint8_t input[32], uint8_t out[32]) {
#ifdef RINHASH_HAVE_LIBARGON2
    if(!input||!out)return 0;
    static const uint8_t salt[]="RinCoinSalt";
    if(!active)
        return argon2_hash(2,64,1,input,32,salt,sizeof salt-1,out,32,NULL,0,Argon2_d,ARGON2_VERSION_13)==ARGON2_OK;
    uint8_t password[32], salt_copy[sizeof salt-1];
    memcpy(password,input,sizeof password);
    memcpy(salt_copy,salt,sizeof salt_copy);
    argon2_context ctx;
    memset(&ctx,0,sizeof ctx);
    ctx.out=out; ctx.outlen=32;
    ctx.pwd=password; ctx.pwdlen=32;
    ctx.salt=salt_copy; ctx.saltlen=sizeof salt_copy;
    ctx.t_cost=2; ctx.m_cost=64; ctx.lanes=1; ctx.threads=1;
    ctx.version=ARGON2_VERSION_13;
    ctx.allocate_cbk=acquire; ctx.free_cbk=release;
    ctx.flags=ARGON2_DEFAULT_FLAGS;
    int result=argon2_ctx(&ctx,Argon2_d);
    rh_secure_zero(password,sizeof password);
    rh_secure_zero(salt_copy,sizeof salt_copy);
    if(active->leased) { release(active->memory,active->capacity); return 0; }
    return result==ARGON2_OK;
#else
    (void)input;(void)out;
    return 0; /* No substitute is labeled as an independent oracle. */
#endif
}

int rh_argon2d_for_backend(rinhash_backend backend,const uint8_t input[32],uint8_t out[32]) {
#ifdef RINHASH_USE_NATIVE_ARGON2D
    return rh_argon2d_native_for_backend(backend,input,out);
#else
    (void)backend;
    return rh_argon2d_oracle(input,out);
#endif
}

int rh_argon2d(const uint8_t input[32],uint8_t out[32]) {
    return rh_argon2d_for_backend(RINHASH_BACKEND_CPU_SCALAR,input,out);
}
