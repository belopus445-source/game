// Minimal Context/ApplicationInfo for the original Unity player's filesystem.
#include <filesystem>
#include <algorithm>
#include <cstring>
#include <cstdarg>
#include <fstream>
#include <sstream>
#include <string>
#include <stdexcept>
extern "C" {
#include "jni_fake.h"
}
namespace fs=std::filesystem;
namespace {std::string lib,apk,data,cache;void *info,*files,*cacheobj,*activity;}
void ss_context(const char* root,void* ctx){auto dir=fs::absolute(root);lib=dir.string();apk=(dir.parent_path()/"game.apk").string();if(!fs::is_regular_file(apk))throw std::runtime_error("missing game.apk");data=(dir/"userdata").string();cache=(dir/"cache").string();fs::create_directories(data);fs::create_directories(cache);info=jni_make_object("android/content/pm/ApplicationInfo");files=jni_make_object("java/io/File");cacheobj=jni_make_object("java/io/File");activity=ctx;}
extern int ss_message_object(void*,const std::string&,va_list*,void**);
extern "C" int ss_context_object(void* obj,const char* n,const char* sig,void** out,va_list* args){if(!activity)return 0;if(ss_message_object(obj,n,args,out))return 1;
 auto str=[&](const char* v){*out=jni_make_string(v);return 1;};
 if(!strcmp(sig,"Ljava/lang/String;")){
  // Android Build string fields are never null, even when no vendor is known.
  if(!strcmp(n,"MANUFACTURER")||!strcmp(n,"BRAND"))return str("unknown");
  if(!strcmp(n,"MODEL")||!strcmp(n,"DEVICE")||!strcmp(n,"PRODUCT"))return str("R36S");
  if(!strcmp(n,"HARDWARE")||!strcmp(n,"BOARD"))return str("rk3326");
  if(!strcmp(n,"CPU_ABI"))return str("arm64-v8a");
  if(!strcmp(n,"CPU_ABI2"))return str("");
 }
 if(!strcmp(n,"loadClass")&&args){const char* leaf=jni_string_utf(va_arg(*args,void*));if(!leaf)return 0;std::string name(leaf);std::replace(name.begin(),name.end(),'.','/');auto t=*static_cast<void***>(fake_env);*out=((void*(*)(void*,const char*))t[6])(fake_env,name.c_str());return 1;}
 if(!strcmp(n,"findLibrary")&&args){const char* leaf=jni_string_utf(va_arg(*args,void*));
  fs::path name=leaf?leaf:"";*out=nullptr;
  if(!name.empty()&&name==name.filename()&&name!="."&&name!=".."){auto so=fs::path(lib)/("lib"+name.string()+".so");if(fs::is_regular_file(so))*out=jni_make_string(so.c_str());}
  fprintf(stderr,"ClassLoader.findLibrary(%s): %s\n",leaf?leaf:"null",*out?"found":"missing");return 1;}
 if(!strcmp(n,"setMessage")&&args){const char* msg=jni_string_utf(va_arg(*args,void*));fprintf(stderr,"Player dialog: %.300s\n",msg?msg:"");*out=obj;return 1;}
 if(!strcmp(n,"getApplicationContext")){*out=activity;return 1;}if(!strcmp(n,"getApplicationInfo")){*out=info;return 1;}
 if(!strcmp(n,"getPackageName"))return str("com.kiloo.subwaysurf");
 if(!strcmp(n,"getPackageCodePath")||!strcmp(n,"getPackageResourcePath"))return str(apk.c_str());
 if(!strcmp(n,"getFilesDir")||!strcmp(n,"getExternalFilesDir")){*out=files;return 1;}if(!strcmp(n,"getCacheDir")){*out=cacheobj;return 1;}
 if((obj==cacheobj||obj==files)&&(!strcmp(n,"getAbsolutePath")||!strcmp(n,"getPath")||!strcmp(n,"toString")))return str(obj==cacheobj?cache.c_str():data.c_str());
 if(obj==info){if(!strcmp(n,"nativeLibraryDir"))return str(lib.c_str());if(!strcmp(n,"sourceDir")||!strcmp(n,"publicSourceDir"))return str(apk.c_str());if(!strcmp(n,"dataDir"))return str(data.c_str());if(!strcmp(n,"splitSourceDirs")){*out=nullptr;return 1;}}

 fprintf(stderr,"context fallback %s %s\n",n,sig);return 0;}
