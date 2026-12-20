#include <signal.h>
#include <pthread.h>
#include <cstdint>
#include <cstring>
#include <cerrno>
#include <unordered_map>
#include <string>
namespace {
using mask=uint64_t;
struct action {int flags;void(*handler)(int);mask blocked;void(*restorer)();};
sigset_t host(mask bits){sigset_t s;sigemptyset(&s);for(int i=1;i<=64;i++)if(bits&(mask(1)<<(i-1)))sigaddset(&s,i);return s;}
mask guest(const sigset_t& s){mask out=0;for(int i=1;i<=64;i++)if(sigismember(&s,i)==1)out|=mask(1)<<(i-1);return out;}
int setaction(int n,const action* in,action* prev){struct sigaction a{},old{};if(in){a.sa_flags=in->flags;a.sa_handler=in->handler;a.sa_mask=host(in->blocked);}int r=sigaction(n,in?&a:nullptr,prev?&old:nullptr);if(!r&&prev)*prev={old.sa_flags,old.sa_handler,guest(old.sa_mask),nullptr};return r;}
int setmask(int how,const mask* in,mask* prev){sigset_t s=host(in?*in:0),old{};int r=sigprocmask(how,in?&s:nullptr,prev?&old:nullptr);if(!r&&prev)*prev=guest(old);return r;}
// pthread_sigmask returns the error number directly (unlike sigprocmask).
int threadmask(int how,const mask* in,mask* prev){sigset_t s=host(in?*in:0),old{};int r=pthread_sigmask(how,in?&s:nullptr,prev?&old:nullptr);if(!r&&prev)*prev=guest(old);return r;}
int member(const mask* m,int n){if(n<1||n>64){errno=EINVAL;return -1;}return (*m>>(n-1))&1;}
int suspend_mask(const mask* in){if(!in){errno=EFAULT;return -1;}sigset_t s=host(*in);return sigsuspend(&s);}
int add(mask* m,int n){if(n<1||n>64){errno=EINVAL;return -1;}*m|=mask(1)<<(n-1);return 0;}
int del(mask* m,int n){if(n<1||n>64){errno=EINVAL;return -1;}*m&=~(mask(1)<<(n-1));return 0;}
int empty(mask* m){*m=0;return 0;}int full(mask* m){*m=~mask(0);return 0;}
}
void gd_signals(std::unordered_map<std::string,void*>& c){c["pthread_sigmask"]=(void*)threadmask;c["sigismember"]=(void*)member;c["sigsuspend"]=(void*)suspend_mask;c["sigaction"]=(void*)setaction;c["sigprocmask"]=(void*)setmask;c["sigemptyset"]=(void*)empty;c["sigfillset"]=(void*)full;c["sigaddset"]=(void*)add;c["sigdelset"]=(void*)del;}
