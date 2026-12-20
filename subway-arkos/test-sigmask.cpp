#include <cassert>
#include <csignal>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <cerrno>
void gd_signals(std::unordered_map<std::string,void*>&);
int main(){std::unordered_map<std::string,void*> api;gd_signals(api);using Set=int(*)(int,const uint64_t*,uint64_t*);auto apply=(Set)api.at("pthread_sigmask");uint64_t one=1ULL<<(SIGUSR1-1),old=0,now=0;assert(!apply(SIG_BLOCK,&one,&old));assert(!apply(SIG_BLOCK,nullptr,&now));assert(now&one);assert(!apply(SIG_SETMASK,&old,nullptr));assert(apply(-1,&one,nullptr)==EINVAL);}
