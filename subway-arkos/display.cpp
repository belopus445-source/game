// SDL owns the platform-specific GBM/X11 native window. Hand Unity an EGL
// surface rather than guessing the type of the host native-window pointer.
#include <SDL.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <cstdio>
#include <string>
#include <cstring>
#include <atomic>
#include <vector>
#include <unordered_map>
extern void* ss_bind_surface(void*,int,int);
namespace {
SDL_Window* window; SDL_GLContext bootstrap; EGLDisplay display; EGLSurface surface;
void* token;EGLint config_id;
EGLDisplay get_display(EGLNativeDisplayType d){return window&&d==EGL_DEFAULT_DISPLAY?display:eglGetDisplay(d);}
// Android can create a fresh native window per config; SDL's window is
// already allocated. Only advertise its config for window-capable queries.
EGLBoolean choose_config(EGLDisplay d,const EGLint* attrs,EGLConfig* out,EGLint cap,EGLint* count){
 if(!window||d!=display||!count||cap<0)return eglChooseConfig(d,attrs,out,cap,count);
 bool wants_window=true;
 if(attrs)for(auto a=attrs;*a!=EGL_NONE;a+=2)if(a[0]==EGL_SURFACE_TYPE)wants_window=(a[1]&EGL_WINDOW_BIT)!=0;
 if(!wants_window)return eglChooseConfig(d,attrs,out,cap,count);
 EGLint n=0;if(!eglChooseConfig(d,attrs,nullptr,0,&n))return EGL_FALSE;
 if(n){std::vector<EGLConfig> list(n);if(!eglChooseConfig(d,attrs,list.data(),n,&n))return EGL_FALSE;
 for(int i=0;i<n;i++){EGLint id=0;if(eglGetConfigAttrib(d,list[i],EGL_CONFIG_ID,&id)&&id==config_id){*count=(!out||cap)?1:0;if(out&&cap)out[0]=list[i];return EGL_TRUE;}}}
 *count=0;return EGL_TRUE;
}
EGLBoolean get_configs(EGLDisplay d,EGLConfig* out,EGLint cap,EGLint* n){if(!window||d!=display)return eglGetConfigs(d,out,cap,n);EGLint attrs[]={EGL_CONFIG_ID,config_id,EGL_NONE};return eglChooseConfig(d,attrs,out,cap,n);}
EGLSurface create_window(EGLDisplay d,EGLConfig cfg,EGLNativeWindowType native,const EGLint*){
 EGLint id=0;if(!window||d!=display||(void*)native!=token||!eglGetConfigAttrib(d,cfg,EGL_CONFIG_ID,&id)||id!=config_id){fprintf(stderr,"SDL surface request rejected (display=%d token=%d config=%d SDL=%d)\n",d==display,(void*)native==token,id,config_id);return EGL_NO_SURFACE;}
 fprintf(stderr,"SDL surface attached config=%d\n",id);
 return surface;
}
EGLBoolean destroy_surface(EGLDisplay d,EGLSurface s){return window&&s==surface&&d==display?EGL_TRUE:eglDestroySurface(d,s);}
std::atomic<unsigned> marked_frames{0},swaps{0};bool check_pixels=false;
// Only sample the guest's real window during the player integration test.
// A test clear, a pbuffer or a successful nativeRender call is not evidence.
void sample_frame(){if(!check_pixels)return;auto i=++swaps;if(i>3 && i%10)return;
 EGLint w=0,h=0;if(!eglQuerySurface(display,surface,EGL_WIDTH,&w)||!eglQuerySurface(display,surface,EGL_HEIGHT,&h)||w<=0||h<=0||w>4096||h>4096)return;
 std::vector<unsigned char> row(4*w);unsigned distinct=0,lit=0;for(int y=1;y<=9;y++){
 glReadPixels(0,h*y/10,w,1,GL_RGBA,GL_UNSIGNED_BYTE,row.data());for(int x=1;x<w;x++){
 int k=4*x;lit+=(row[k]|row[k+1]|row[k+2])>8;
 distinct+=abs(int(row[k])-int(row[k-4]))+abs(int(row[k+1])-int(row[k-3]))+abs(int(row[k+2])-int(row[k-2]))>24;}}
 if(distinct>=6 && lit>=20)++marked_frames;
 if(i<=3||i%30==0)fprintf(stderr,"Unity display: swap=%u detailed=%u edges=%u lit=%u\n",i,marked_frames.load(),distinct,lit);}
EGLBoolean swap(EGLDisplay d,EGLSurface s){if(window&&d==display&&s==surface){sample_frame();SDL_GL_SwapWindow(window);return EGL_TRUE;}return eglSwapBuffers(d,s);}
__eglMustCastToProperFunctionPointerType get_proc(const char* name){
 if(!name)return nullptr;
 #define LOCAL(n,f) if(!strcmp(name,n))return reinterpret_cast<__eglMustCastToProperFunctionPointerType>(f);
 LOCAL("eglChooseConfig",choose_config) LOCAL("eglGetConfigs",get_configs) LOCAL("eglGetDisplay",get_display) LOCAL("eglCreateWindowSurface",create_window) LOCAL("eglDestroySurface",destroy_surface) LOCAL("eglSwapBuffers",swap)
 #undef LOCAL
 return eglGetProcAddress(name);
}
}
void ss_display_imports(std::unordered_map<std::string,void*>& s){s["eglChooseConfig"]=(void*)choose_config;s["eglGetConfigs"]=(void*)get_configs;s["eglGetProcAddress"]=(void*)get_proc;s["eglGetDisplay"]=(void*)get_display;s["eglCreateWindowSurface"]=(void*)create_window;s["eglDestroySurface"]=(void*)destroy_surface;s["eglSwapBuffers"]=(void*)swap;}
bool ss_open_display(void* java_surface){
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)<0)return false;
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
 SDL_GL_SetAttribute(SDL_GL_RED_SIZE,8);SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE,8);SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE,8);SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,8);SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE,8);
 window=SDL_CreateWindow("Subway Surfers",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,360,480,SDL_WINDOW_OPENGL);
 if(!window||!(bootstrap=SDL_GL_CreateContext(window))){fprintf(stderr,"SDL/GLES: %s\n",SDL_GetError());return false;}
 display=eglGetCurrentDisplay();surface=eglGetCurrentSurface(EGL_DRAW);int w,h;SDL_GL_GetDrawableSize(window,&w,&h);
 if(display==EGL_NO_DISPLAY||surface==EGL_NO_SURFACE||!eglQuerySurface(display,surface,EGL_CONFIG_ID,&config_id))return false;
 token=ss_bind_surface(java_surface,w,h);return token && SDL_GL_MakeCurrent(window,nullptr)==0;
}
// Check the SAME surface returned to an Android client, with a separate context.
int ss_display_check(){int java_surface; if(!ss_open_display(&java_surface))return 1;
 EGLDisplay d=get_display(EGL_DEFAULT_DISPLAY);EGLConfig cfg=nullptr;EGLint n;EGLint attrs[]={EGL_CONFIG_ID,config_id,EGL_NONE};if(!eglChooseConfig(d,attrs,&cfg,1,&n)||n!=1)return 1;
 auto s=create_window(d,cfg,(EGLNativeWindowType)token,nullptr);EGLint ctxattrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};auto ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxattrs);if(!eglMakeCurrent(d,s,s,ctx))return 1;
 glClearColor(.25,.5,.75,1);glClear(GL_COLOR_BUFFER_BIT);unsigned char p[4]={};glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);bool ok=glGetError()==GL_NO_ERROR&&p[0]>50&&p[0]<80&&p[1]>110&&p[1]<145&&p[2]>175&&p[2]<210;swap(d,s);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,ctx);SDL_GL_DeleteContext(bootstrap);SDL_DestroyWindow(window);SDL_Quit();return ok?0:1;}

void ss_watch_frames(){check_pixels=true;}
bool ss_visible_frame(){return marked_frames.load()>0;}
