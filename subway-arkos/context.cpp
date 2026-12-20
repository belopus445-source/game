// Minimal Context/ApplicationInfo for the original Unity player's filesystem.
#include <filesystem>
#include <cstring>
#include <string>
#include <stdexcept>
extern "C" {
#include "jni_fake.h"
}
namespace fs=std::filesystem;
namespace {std::string lib,apk,data,cache;void *info,*files,*cacheobj,*activity;}
void ss_context(const char* root,void* ctx){auto dir=fs::absolute(root);lib=dir.string();apk=(dir.parent_path()/"game.apk").string();if(!fs::is_regular_file(apk))throw std::runtime_error("missing game.apk");data=(dir/"userdata").string();cache=(dir/"cache").string();fs::create_directories(data);fs::create_directories(cache);info=jni_make_object("android/content/pm/ApplicationInfo");files=jni_make_object("java/io/File");cacheobj=jni_make_object("java/io/File");activity=ctx;}
extern "C" int ss_context_object(void* obj,const char* n,const char* sig,void** out){if(!activity)return 0;
 auto str=[&](const char* v){*out=jni_make_string(v);return 1;};
 if(!strcmp(n,"getApplicationContext")){*out=activity;return 1;}if(!strcmp(n,"getApplicationInfo")){*out=info;return 1;}
 if(!strcmp(n,"getPackageName"))return str("com.kiloo.subwaysurf");
 if(!strcmp(n,"getPackageCodePath")||!strcmp(n,"getPackageResourcePath"))return str(apk.c_str());
 if(!strcmp(n,"getFilesDir")||!strcmp(n,"getExternalFilesDir")){*out=files;return 1;}if(!strcmp(n,"getCacheDir")){*out=cacheobj;return 1;}
 if((obj==cacheobj||obj==files)&&(!strcmp(n,"getAbsolutePath")||!strcmp(n,"getPath")||!strcmp(n,"toString")))return str(obj==cacheobj?cache.c_str():data.c_str());
 if(obj==info){if(!strcmp(n,"nativeLibraryDir"))return str(lib.c_str());if(!strcmp(n,"sourceDir")||!strcmp(n,"publicSourceDir"))return str(apk.c_str());if(!strcmp(n,"dataDir"))return str(data.c_str());if(!strcmp(n,"splitSourceDirs")){*out=nullptr;return 1;}}
 if(!strcmp(n,"versionName"))return str("99334");
 fprintf(stderr,"context fallback %s %s\n",n,sig);return 0;}
