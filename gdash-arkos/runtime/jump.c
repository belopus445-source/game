/* Bionic's sigjmp_buf is smaller than glibc's. Keep host buffers separate;
   tail-call the real implementation so it captures the guest caller frame. */
#include <setjmp.h>
#include <stdlib.h>
static _Thread_local struct {void *key; sigjmp_buf buf;} slots[64];
static struct __jmp_buf_tag *lookup(void *key,int create){
 for(unsigned i=0;i<64;i++){
  if(slots[i].key==key)return slots[i].buf;
  if(!slots[i].key&&create){slots[i].key=key;return slots[i].buf;}
 }abort();
}
int gd_sigsetjmp(struct __jmp_buf_tag *key,int mask){
 struct __jmp_buf_tag *host=lookup(key,1);
 __attribute__((musttail)) return __sigsetjmp(host,mask);
}
void gd_siglongjmp(void *key,int value){siglongjmp(lookup(key,0),value);}
