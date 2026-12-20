// Keep Unity's registered native methods (JNI signatures are part of the key).
#include <mcpelauncher/linker.h>
extern "C" {
#include "jni_fake.h"
}
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <map>
#include <mutex>
#include <string>
#include <tuple>
namespace {
struct Native {const char *name,*sig;void* function;};
using Key=std::tuple<std::string,std::string,std::string>;
std::mutex lock;
std::map<void*,std::string> names;std::map<std::string,void*> classes;
std::map<Key,void*> methods;
using Member=void*(*)(void*,void*,const char*,const char*);Member get_method,get_static;
void* trace_method(void* e,void* c,const char* n,const char* s){fprintf(stderr,"JNI lookup %s %s\n",n,s);return get_method(e,c,n,s);}
void* trace_static(void* e,void* c,const char* n,const char* s){fprintf(stderr,"JNI lookup %s %s\n",n,s);return get_static(e,c,n,s);}
void* (*base_find)(void*,const char*);
void* find(void* env,const char* name){if(!name)return nullptr;std::lock_guard<std::mutex> hold(lock);auto& cls=classes[name];if(!cls){cls=base_find(env,name);names[cls]=name;}return cls;}
int reg(void*,void* cls,const Native* native,int n){std::lock_guard<std::mutex> hold(lock);auto it=names.find(cls);if(it==names.end()||n<0||(!native&&n))return -1;for(int i=0;i<n;i++){auto& m=native[i];if(!m.name||!m.sig||!m.function)return -1;methods[{it->second,m.name,m.sig}]=m.function;fprintf(stderr,"JNI %s %s %s\n",it->second.c_str(),m.name,m.sig);}return 0;}
}
std::string ss_class(void* cls){std::lock_guard<std::mutex> l(lock);auto it=names.find(cls);return it==names.end()?"":it->second;}
void* ss_native(const char* cls,const char* n,const char* sig){std::lock_guard<std::mutex> l(lock);auto it=methods.find({cls,n,sig});return it==methods.end()?nullptr:it->second;}
extern void ss_events_init();
int ss_jni(void* main,void* unity,void* il2cpp){jni_init();ss_events_init();auto table=*static_cast<void***>(fake_env);if(std::getenv("SS_CAPTURE_STALL")){get_method=(Member)table[33];get_static=(Member)table[113];table[33]=(void*)trace_method;table[113]=(void*)trace_static;}base_find=(decltype(base_find))table[6];table[6]=(void*)find;table[215]=(void*)reg;
 for(auto handle:{main,unity,il2cpp}){auto onload=(int(*)(void*,void*))linker::dlsym(handle,"JNI_OnLoad");if(!onload)continue;int version=onload(fake_vm,nullptr);if(version<0x10001)return 1;}
 fprintf(stderr,"Registered native methods: %zu\n",methods.size());return methods.empty();}
extern void ss_watch_frames();extern bool ss_visible_frame();
extern bool ss_open_display(void*);
extern void ss_context(const char*,void*);
int ss_player(const char* root){
 auto lookup=[](const char* n,const char* sig)->void*{auto it=methods.find({"com/unity3d/player/UnityPlayer",n,sig});return it==methods.end()?nullptr:it->second;};
 auto init=(void(*)(void*,void*,void*))lookup("initJni","(Landroid/content/Context;)V");auto gfx=(void(*)(void*,void*,int,void*))lookup("nativeRecreateGfxState","(ILandroid/view/Surface;)V");auto focus=(void(*)(void*,void*,unsigned char))lookup("nativeFocusChanged","(Z)V");auto resume=(void(*)(void*,void*))lookup("nativeResume","()V");auto render=(unsigned char(*)(void*,void*))lookup("nativeRender","()Z");
 if(!init||!gfx||!focus||!resume||!render)return 1;
 void* player=jni_make_object("com/unity3d/player/UnityPlayer");void* activity=jni_make_object("com/unity3d/player/UnityPlayerActivity");void* surface=jni_make_object("android/view/Surface");
 ss_context(root,activity);
 if(!ss_open_display(surface))return 1;
 ss_watch_frames();
 fprintf(stderr,"Unity lifecycle: initJni\n");init(fake_env,player,activity);
 fprintf(stderr,"Unity lifecycle: surface\n");gfx(fake_env,player,0,surface);auto changed=(void(*)(void*,void*))lookup("nativeSendSurfaceChangedEvent","()V");if(changed)changed(fake_env,player);
 fprintf(stderr,"Unity lifecycle: resume\n");resume(fake_env,player);focus(fake_env,player,1);
 if(std::getenv("SS_CAPTURE_STALL"))alarm(18);
 fprintf(stderr,"Unity lifecycle: render\n");for(unsigned i=0;i<120;i++){if(i<3||i%30==0)fprintf(stderr,"Unity render call %u\n",i);if(!render(fake_env,player)){fprintf(stderr,"Player requested shutdown, frame %u\n",i);return 1;}}
 alarm(0);if(!ss_visible_frame()){fprintf(stderr,"No detailed frame presented\n");return 1;} fprintf(stderr,"120 render calls returned with visible content\n");return 0;
}
