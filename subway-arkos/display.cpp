// SDL owns the platform-specific GBM/X11 native window. Hand Unity an EGL
// surface rather than guessing the type of the host native-window pointer.
#include <SDL.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <cstdio>
#include <string>
#include <cstring>
#include <unordered_map>
extern void* ss_bind_surface(void*,int,int);
namespace {
SDL_Window* window; SDL_GLContext bootstrap; EGLDisplay display; EGLSurface surface;
void* token;EGLint config_id;
EGLDisplay get_display(EGLNativeDisplayType d){return window&&d==EGL_DEFAULT_DISPLAY?display:eglGetDisplay(d);}
EGLSurface create_window(EGLDisplay d,EGLConfig cfg,EGLNativeWindowType native,const EGLint*){
 EGLint id=0;if(!window||d!=display||(void*)native!=token||!eglGetConfigAttrib(d,cfg,EGL_CONFIG_ID,&id)||id!=config_id)return EGL_NO_SURFACE;
 return surface;
}
EGLBoolean destroy_surface(EGLDisplay d,EGLSurface s){return window&&s==surface&&d==display?EGL_TRUE:eglDestroySurface(d,s);}
EGLBoolean swap(EGLDisplay d,EGLSurface s){if(window&&d==display&&s==surface){SDL_GL_SwapWindow(window);return EGL_TRUE;}return eglSwapBuffers(d,s);}
__eglMustCastToProperFunctionPointerType get_proc(const char* name){
 if(!name)return nullptr;
 #define LOCAL(n,f) if(!strcmp(name,n))return reinterpret_cast<__eglMustCastToProperFunctionPointerType>(f);
 LOCAL("eglGetDisplay",get_display) LOCAL("eglCreateWindowSurface",create_window) LOCAL("eglDestroySurface",destroy_surface) LOCAL("eglSwapBuffers",swap)
 #undef LOCAL
 return eglGetProcAddress(name);
}
}
void ss_display_imports(std::unordered_map<std::string,void*>& s){s["eglGetProcAddress"]=(void*)get_proc;s["eglGetDisplay"]=(void*)get_display;s["eglCreateWindowSurface"]=(void*)create_window;s["eglDestroySurface"]=(void*)destroy_surface;s["eglSwapBuffers"]=(void*)swap;}
bool ss_open_display(void* java_surface){
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)<0)return false;
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
 window=SDL_CreateWindow("Subway Surfers",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,360,480,SDL_WINDOW_OPENGL);
 if(!window||!(bootstrap=SDL_GL_CreateContext(window))){fprintf(stderr,"SDL/GLES: %s\n",SDL_GetError());return false;}
 display=eglGetCurrentDisplay();surface=eglGetCurrentSurface(EGL_DRAW);int w,h;SDL_GL_GetDrawableSize(window,&w,&h);
 if(display==EGL_NO_DISPLAY||surface==EGL_NO_SURFACE||!eglQuerySurface(display,surface,EGL_CONFIG_ID,&config_id))return false;
 token=ss_bind_surface(java_surface,w,h);return token!=nullptr;
}
// Check the SAME surface returned to an Android client, with a separate context.
int ss_display_check(){int java_surface; if(!ss_open_display(&java_surface))return 1;
 EGLDisplay d=get_display(EGL_DEFAULT_DISPLAY);EGLConfig cfg=nullptr;EGLint n;EGLint attrs[]={EGL_CONFIG_ID,config_id,EGL_NONE};if(!eglChooseConfig(d,attrs,&cfg,1,&n)||n!=1)return 1;
 auto s=create_window(d,cfg,(EGLNativeWindowType)token,nullptr);EGLint ctxattrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};auto ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctxattrs);if(!eglMakeCurrent(d,s,s,ctx))return 1;
 glClearColor(.25,.5,.75,1);glClear(GL_COLOR_BUFFER_BIT);unsigned char p[4]={};glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);bool ok=glGetError()==GL_NO_ERROR&&p[0]>50&&p[0]<80&&p[1]>110&&p[1]<145&&p[2]>175&&p[2]<210;swap(d,s);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,ctx);SDL_GL_DeleteContext(bootstrap);SDL_DestroyWindow(window);SDL_Quit();return ok?0:1;}
