#include <mcpelauncher/linker.h>
#include <SDL.h>
#include <GLES2/gl2.h>
#include <algorithm>
#include <filesystem>
#include <cstdio>
#include <cstdlib>
extern "C" {
#include "jni_fake.h"
#include "paths.h"
#include "prefs.h"
#include "config.h"
int net_is_available(){return 0;} const char* net_user_id(){return "";}
static bool quit=false;
void gd_request_quit(){quit=true;}
void gd_open_ime_keyboard(){SDL_StartTextInput();}
void gd_show_edittext_dialog(const char*,const char*,int){SDL_StartTextInput();}
}
template<class F> static F sym(void* h,const char* name){auto p=linker::dlsym(h,name);if(!p){fprintf(stderr,"Missing export %s\n",name);exit(1);}return reinterpret_cast<F>(p);}
void game_paths(){paths_init(nullptr);std::filesystem::create_directories(path_save());for(auto name:{"CCGameManager.dat","CCGameManager2.dat","CCGameManager.dat.bak","CCLocalLevels.dat","CCLocalLevels2.dat","CCLocalLevels.dat.bak"}){auto p=std::filesystem::path(path_save())/name;if(auto f=fopen(p.c_str(),"ab"))fclose(f);else {perror(p.c_str());exit(1);}}prefs_load(path_prefs());read_config(path_config());}
static void draw_cursor(int x,int y){
 GLint box[4];GLfloat clear[4];GLboolean mask[4];GLboolean clipped=glIsEnabled(GL_SCISSOR_TEST);
 glGetIntegerv(GL_SCISSOR_BOX,box);glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);glGetBooleanv(GL_COLOR_WRITEMASK,mask);
 glEnable(GL_SCISSOR_TEST);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);y=screen_height-1-y;
 for(int i=0;i<2;i++){int thick=3-2*i;glClearColor(i,i,i,1);glScissor(x-7,y-thick/2,15,thick);glClear(GL_COLOR_BUFFER_BIT);glScissor(x-thick/2,y-7,thick,15);glClear(GL_COLOR_BUFFER_BIT);}
 glClearColor(clear[0],clear[1],clear[2],clear[3]);glColorMask(mask[0],mask[1],mask[2],mask[3]);glScissor(box[0],box[1],box[2],box[3]);if(!clipped)glDisable(GL_SCISSOR_TEST);
}
int play(void* game,void* fmod,const char* assetRoot,bool smoke){
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)!=0){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,16);SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE,8);
 auto w=SDL_CreateWindow("Geometry Dash",0,0,640,480,SDL_WINDOW_OPENGL|(smoke?0:SDL_WINDOW_FULLSCREEN_DESKTOP));auto ctx=w?SDL_GL_CreateContext(w):nullptr;if(!ctx){fprintf(stderr,"GLES: %s\n",SDL_GetError());return 1;}SDL_GL_GetDrawableSize(w,&screen_width,&screen_height);SDL_GL_SetSwapInterval(1);
 jni_init();for(auto h:{fmod,game}){auto cb=(int(*)(void*,void*))linker::dlsym(h,"JNI_OnLoad");if(cb&&cb(fake_vm,nullptr)<0){fprintf(stderr,"JNI_OnLoad failed\n");return 1;}}
 auto files=sym<void*(*)()>(game,"_ZN7cocos2d11CCFileUtils15sharedFileUtilsEv")();sym<void(*)(void*,const char*)>(game,"_ZN7cocos2d11CCFileUtils13addSearchPathEPKc")(files,assetRoot);
 #define N(name) "Java_org_cocos2dx_lib_Cocos2dxRenderer_native" name
 auto init=sym<void(*)(void*,void*,int,int)>(game,N("Init"));auto frame=sym<void(*)(void*,void*)>(game,N("Render"));
 using Touch=void(*)(void*,void*,int,float,float,double);auto down=sym<Touch>(game,N("TouchesBegin")),up=sym<Touch>(game,N("TouchesEnd"));auto back=sym<unsigned char(*)(void*,void*,int)>(game,N("KeyDown"));
 fprintf(stderr,"Calling original nativeInit %dx%d\n",screen_width,screen_height);init(fake_env,nullptr,screen_width,screen_height);SDL_GameController* pad=nullptr;
 for(int i=0;i<SDL_NumJoysticks()&&!pad;i++)pad=SDL_GameControllerOpen(i);
 auto move=sym<void(*)(void*,void*,void*,void*,void*,double)>(game,N("TouchesMove"));
 const int finger=0;void* ids=jni_make_int_array(1,&finger),*xs=jni_make_float_array(1,nullptr),*ys=jni_make_float_array(1,nullptr);
 float x=screen_width*.5f,y=screen_height*.5f;bool held=false;Uint32 last=SDL_GetTicks();
 // Independent Android finger IDs: pointer=0, left=1, right=2, jump=3.
 bool platform=false,active[3]={};
 const char* xkey[]={"r36.left.x","r36.right.x","r36.jump.x"};
 const char* ykey[]={"r36.left.y","r36.right.y","r36.jump.y"};
 float ax[]={.09f,.23f,.85f},ay[]={.86f,.86f,.86f};
 for(int i=0;i<3;i++){ax[i]=screen_width*std::clamp(prefs_get_float(xkey[i],ax[i]),0.f,1.f);ay[i]=screen_height*std::clamp(prefs_get_float(ykey[i],ay[i]),0.f,1.f);}
 auto gm=sym<void*(*)()>(game,"_ZN11GameManager11sharedStateEv");
 auto save=[&](){auto manager=gm();if(!manager)return false;auto wait=(void(*)(void*,double))linker::dlsym(game,"_ZN8GManager11waitForSaveEd");if(wait)wait(manager,30);sym<void(*)(void*)>(game,"_ZN11GameManager11doQuickSaveEv")(manager);if(wait)wait(manager,30);std::error_code ec;auto size=std::filesystem::file_size(std::filesystem::path(path_save())/"CCGameManager.dat",ec);if(ec||!size){fprintf(stderr,"No game progress file in %s after save\n",path_save());return false;}return true;};
 Uint32 saved=SDL_GetTicks();unsigned prev=0;
 for(unsigned f=0;!quit;f++){
 SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT)quit=true;if((e.type==SDL_CONTROLLERBUTTONDOWN&&e.cbutton.button==SDL_CONTROLLER_BUTTON_B)||(e.type==SDL_KEYDOWN&&e.key.keysym.sym==SDLK_ESCAPE))back(fake_env,nullptr,4);}
 auto btn=[&](auto b){return pad&&SDL_GameControllerGetButton(pad,b);};auto keys=SDL_GetKeyboardState(nullptr);if(btn(SDL_CONTROLLER_BUTTON_START)&&btn(SDL_CONTROLLER_BUTTON_BACK))break;
 auto axis=[&](auto a){int v=pad?SDL_GameControllerGetAxis(pad,a):0;return abs(v)>5000?v/32768.f:0.f;};Uint32 now=SDL_GetTicks();float dt=std::min(.05f,(now-last)*.001f);last=now;
 unsigned options=btn(SDL_CONTROLLER_BUTTON_Y)|(btn(SDL_CONTROLLER_BUTTON_LEFTSHOULDER)<<1)|(btn(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)<<2)|(btn(SDL_CONTROLLER_BUTTON_X)<<3);
 unsigned edge=options&~prev;prev=options;
 if(edge&1){if(held){up(fake_env,nullptr,0,x,y,now*.001);held=false;}for(int i=0;i<3;i++)if(active[i]){up(fake_env,nullptr,i+1,ax[i],ay[i],now*.001);active[i]=false;}platform=!platform;}
 if(platform){
 float horizontal=axis(SDL_CONTROLLER_AXIS_LEFTX);bool l=horizontal<-.4f||btn(SDL_CONTROLLER_BUTTON_DPAD_LEFT),r=horizontal>.4f||btn(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
 bool pressed[]={l&&!r,r&&!l,btn(SDL_CONTROLLER_BUTTON_A)};
 for(int pass=0;pass<=1;pass++)for(int i=0;i<3;i++)if(pressed[i]==bool(pass)&&pressed[i]!=active[i]){(pressed[i]?down:up)(fake_env,nullptr,i+1,ax[i],ay[i],now*.001);active[i]=pressed[i];}
 }else{
 float px=x,py=y; x=std::clamp(x+dt*320*(axis(SDL_CONTROLLER_AXIS_LEFTX)+btn(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)-btn(SDL_CONTROLLER_BUTTON_DPAD_LEFT)+keys[SDL_SCANCODE_RIGHT]-keys[SDL_SCANCODE_LEFT]),0.f,float(screen_width-1));y=std::clamp(y+dt*320*(axis(SDL_CONTROLLER_AXIS_LEFTY)+btn(SDL_CONTROLLER_BUTTON_DPAD_DOWN)-btn(SDL_CONTROLLER_BUTTON_DPAD_UP)+keys[SDL_SCANCODE_DOWN]-keys[SDL_SCANCODE_UP]),0.f,float(screen_height-1));
 bool hit=btn(SDL_CONTROLLER_BUTTON_A)||keys[SDL_SCANCODE_SPACE];if(hit!=held){(hit?down:up)(fake_env,nullptr,0,x,y,now*.001);held=hit;}
 if(hit&&(x!=px||y!=py)){jni_prim_array_fill(xs,&x,1,sizeof x);jni_prim_array_fill(ys,&y,1,sizeof y);move(fake_env,nullptr,ids,xs,ys,now*.001);}
 for(int i=0;i<3;i++)if(edge&(2u<<i)){ax[i]=x;ay[i]=y;prefs_set_float(xkey[i],x/screen_width);prefs_set_float(ykey[i],y/screen_height);}
 }
 frame(fake_env,nullptr);
 if(smoke&&f==119){unsigned char pixels[32*32*4];glReadPixels(screen_width/2-16,screen_height/2-16,32,32,GL_RGBA,GL_UNSIGNED_BYTE,pixels);bool lit=false;for(unsigned i=0;i<sizeof pixels;i+=4)lit|=pixels[i]||pixels[i+1]||pixels[i+2];if(!lit){fprintf(stderr,"No visible centre pixels after 120 frames\n");return 1;}puts("120 original frames, nonblack readback");break;}
 if(!smoke&&now-saved>=60000){save();saved=now;}
 if(!smoke&&!platform)draw_cursor((int)x,(int)y);
 SDL_GL_SwapWindow(w);if(!smoke)SDL_Delay(1);
 }
 if(smoke&&getenv("GD_ROUNDTRIP")){
 auto get=sym<bool(*)(void*,const char*)>(game,"_ZN11GameManager15getGameVariableEPKc");auto set=sym<void(*)(void*,const char*,bool)>(game,"_ZN11GameManager15setGameVariableEPKcb");const char* key="r36s-save-test";
 if(getenv("GD_ROUNDTRIP")[0]=='r'){if(!get(gm(),key)){fprintf(stderr,"Saved value not restored\n");return 1;}}else{set(gm(),key,true);if(!save())return 1;}
 }else if(!smoke){if(!save())return 1;sym<void(*)(void*,void*)>(game,N("OnPause"))(fake_env,nullptr);}
 if(pad)SDL_GameControllerClose(pad);return 0;
}
