#include <algorithm>
#include <vector>
#include <SDL.h>
#include <GLES2/gl2.h>
#include <mcpelauncher/linker.h>
#include <filesystem>
#include <cstdio>
extern "C" {
#include "jni_fake.h"
}
using Obj=void*;
int wk_frames(void* h,const std::filesystem::path& root,bool smoke){
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER))return 1;
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
 auto w=SDL_CreateWindow("Wall Kickers",0,0,640,480,SDL_WINDOW_OPENGL|(smoke?0:SDL_WINDOW_FULLSCREEN_DESKTOP));if(!w||!SDL_GL_CreateContext(w)){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
 auto fn=[&](const char* n){return linker::dlsym(h,(std::string("Java_com_kumobius_android_NativeInterface_Native")+n).c_str());};
 auto init=(void(*)(Obj,Obj,Obj,Obj,Obj,int,int,int,int,int,int,Obj,Obj,int))fn("Init");auto activate=(void(*)(Obj,Obj,Obj))fn("Activate");auto render=(void(*)(Obj,Obj,Obj,float,int))fn("Render");if(!init||!activate||!render)return 1;
 jni_init();if(auto load=(int(*)(Obj,Obj))linker::dlsym(h,"JNI_OnLoad"))if(load(fake_vm,nullptr)<0)return 1;
 auto cls=jni_make_object("com/kumobius/android/NativeInterface"),res=jni_make_object("com/kumobius/android/INativeResponder");std::filesystem::create_directories(root/"save");
 int width,height;SDL_GL_GetDrawableSize(w,&width,&height);
 fprintf(stderr,"Kumo native init\n");init(fake_env,cls,res,jni_make_string((root/"game.apk").c_str()),jni_make_string((root/"save").c_str()),width,height,0,0,0,0,jni_make_string("en"),jni_make_string("ArkOS"),0);
 fprintf(stderr,"Kumo native activate\n");activate(fake_env,cls,res);using Touch=void(*)(Obj,Obj,Obj,int,float,float,float);auto down=(Touch)fn("PointerDown"),up=(Touch)fn("PointerUp"),move=(Touch)fn("PointerMove");auto stop=(void(*)(Obj,Obj,Obj))fn("Deactivate");if(!down||!up||!move||!stop)return 1;
 SDL_GameController*pad=nullptr;for(int i=0;i<SDL_NumJoysticks()&&!pad;i++)pad=SDL_GameControllerOpen(i);
 float x=width*.5f,y=height*.5f;bool held=false;Uint32 last=SDL_GetTicks();for(int i=0;;i++){
 SDL_Event e;bool quit=false;while(SDL_PollEvent(&e))if(e.type==SDL_QUIT)quit=true;
 auto btn=[&](SDL_GameControllerButton b){return pad&&SDL_GameControllerGetButton(pad,b);};if(quit||(btn(SDL_CONTROLLER_BUTTON_START)&&btn(SDL_CONTROLLER_BUTTON_BACK)))break;
 SDL_Delay(16);auto now=SDL_GetTicks();float dt=std::min(.08f,(now-last)*.001f);last=now;float oldx=x,oldy=y;auto axis=[&](SDL_GameControllerAxis a){float v=pad?SDL_GameControllerGetAxis(pad,a)/32768.f:0;return fabsf(v)>.2f?v:0.f;};x=std::clamp(x+dt*280*(axis(SDL_CONTROLLER_AXIS_LEFTX)+btn(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)-btn(SDL_CONTROLLER_BUTTON_DPAD_LEFT)),0.f,float(width-1));y=std::clamp(y+dt*280*(axis(SDL_CONTROLLER_AXIS_LEFTY)+btn(SDL_CONTROLLER_BUTTON_DPAD_DOWN)-btn(SDL_CONTROLLER_BUTTON_DPAD_UP)),0.f,float(height-1));bool touch=smoke?(i>=200&&i<215):btn(SDL_CONTROLLER_BUTTON_A);if(held!=touch){(touch?down:up)(fake_env,cls,res,0,x,y,touch?1.f:0.f);held=touch;}else if(held&&(x!=oldx||y!=oldy))move(fake_env,cls,res,0,x,y,1.f);
 render(fake_env,cls,res,dt,0);if(smoke&&i==299){std::vector<unsigned char> p(width*height*4);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,p.data());int transitions=0;for(size_t j=4;j<p.size();j+=4)transitions+=memcmp(p.data()+j,p.data()+j-4,3)!=0;if(transitions<500){fprintf(stderr,"No detailed game image: %d transitions\n",transitions);return 1;}break;}
 if(!smoke){GLboolean sc=glIsEnabled(GL_SCISSOR_TEST);GLint box[4];GLfloat color[4];glGetIntegerv(GL_SCISSOR_BOX,box);glGetFloatv(GL_COLOR_CLEAR_VALUE,color);glEnable(GL_SCISSOR_TEST);glClearColor(1,1,1,1);glScissor(int(x)-4,height-1-int(y),9,1);glClear(GL_COLOR_BUFFER_BIT);glScissor(int(x),height-5-int(y),1,9);glClear(GL_COLOR_BUFFER_BIT);glScissor(box[0],box[1],box[2],box[3]);glClearColor(color[0],color[1],color[2],color[3]);if(!sc)glDisable(GL_SCISSOR_TEST);}SDL_GL_SwapWindow(w);}stop(fake_env,cls,res);if(pad)SDL_GameControllerClose(pad);return 0;
}
