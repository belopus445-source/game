// Keep Unity's registered native methods (JNI signatures are part of the key).
#include <mcpelauncher/linker.h>
extern "C" {
#include "jni_fake.h"
}
#include <cstdio>
#include <map>
#include <mutex>
#include <string>
#include <tuple>
namespace {
struct Native {const char *name,*sig;void* function;};
using Key=std::tuple<std::string,std::string,std::string>;
std::mutex lock;
std::map<void*,std::string> names;
std::map<Key,void*> methods;
void* (*base_find)(void*,const char*);
void* find(void* env,const char* name){auto cls=base_find(env,name);if(cls&&name){std::lock_guard<std::mutex> hold(lock);names[cls]=name;}return cls;}
int reg(void*,void* cls,const Native* native,int n){std::lock_guard<std::mutex> hold(lock);auto it=names.find(cls);if(it==names.end()||n<0||(!native&&n))return -1;for(int i=0;i<n;i++){auto& m=native[i];if(!m.name||!m.sig||!m.function)return -1;methods[{it->second,m.name,m.sig}]=m.function;fprintf(stderr,"JNI %s %s %s\n",it->second.c_str(),m.name,m.sig);}return 0;}
}
int ss_jni(void* main,void* unity){jni_init();auto table=*static_cast<void***>(fake_env);base_find=(decltype(base_find))table[6];table[6]=(void*)find;table[215]=(void*)reg;
 for(auto handle:{main,unity}){auto onload=(int(*)(void*,void*))linker::dlsym(handle,"JNI_OnLoad");if(!onload)continue;int version=onload(fake_vm,nullptr);if(version<0x10001)return 1;}
 fprintf(stderr,"Registered native methods: %zu\n",methods.size());return methods.empty();}
