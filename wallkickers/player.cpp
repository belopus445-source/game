#include <SDL.h>
#include <GLES2/gl2.h>
#include <mcpelauncher/linker.h>
#include <filesystem>
#include <cstdio>
extern "C" {
#include "jni_fake.h"
}
using Obj=void*;
int wk_frames(void* h,const std::filesystem::path& root){
 if(SDL_Init(SDL_INIT_VIDEO))return 1;
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
 auto w=SDL_CreateWindow("Wall Kickers",0,0,360,480,SDL_WINDOW_OPENGL);if(!w||!SDL_GL_CreateContext(w)){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
 auto fn=[&](const char* n){return linker::dlsym(h,(std::string("Java_com_kumobius_android_NativeInterface_Native")+n).c_str());};
 auto init=(void(*)(Obj,Obj,Obj,Obj,Obj,int,int,int,int,int,int,Obj,Obj,int))fn("Init");auto activate=(void(*)(Obj,Obj,Obj))fn("Activate");auto render=(void(*)(Obj,Obj,Obj,float,int))fn("Render");if(!init||!activate||!render)return 1;
 jni_init();if(auto load=(int(*)(Obj,Obj))linker::dlsym(h,"JNI_OnLoad"))if(load(fake_vm,nullptr)<0)return 1;
 auto cls=jni_make_object("com/kumobius/android/NativeInterface"),res=jni_make_object("com/kumobius/android/INativeResponder");std::filesystem::create_directories(root/"save");
 fprintf(stderr,"Kumo native init\n");init(fake_env,cls,res,jni_make_string((root/"game.apk").c_str()),jni_make_string((root/"save").c_str()),360,480,0,0,0,0,jni_make_string("en"),jni_make_string("ArkOS"),0);
 fprintf(stderr,"Kumo native activate\n");activate(fake_env,cls,res);for(int i=0;i<180;i++){SDL_Delay(16);render(fake_env,cls,res,1.f/60,0);if(i==179){static unsigned char p[360*480*4];glReadPixels(0,0,360,480,GL_RGBA,GL_UNSIGNED_BYTE,p);int changes=0;for(unsigned j=4;j<sizeof p;j+=4)changes+=memcmp(p+j,p,3)!=0;fprintf(stderr,"Distinct-from-corner pixels: %d; GL error %x\n",changes,glGetError());if(changes<500){fprintf(stderr,"No detailed original frame\n");return 1;}}SDL_GL_SwapWindow(w);}return 0;
}
