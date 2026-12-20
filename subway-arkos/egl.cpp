// Import the Linux driver's EGL entry points. Unity's Android native window
// still needs a platform adapter; don't pass a Java Surface to a Linux driver.
#include <mcpelauncher/linker.h>
#include <cstdio>
void ss_egl(){auto lib=::dlopen("libEGL.so.1",RTLD_NOW|RTLD_LOCAL);if(!lib){fprintf(stderr,"EGL: %s\n",::dlerror());return;}
 std::unordered_map<std::string,void*> s;for(const char* name:{"eglGetDisplay","eglInitialize","eglTerminate","eglChooseConfig","eglGetConfigs","eglGetConfigAttrib","eglGetError","eglQueryString","eglBindAPI","eglQueryAPI","eglCreateContext","eglDestroyContext","eglQueryContext","eglGetCurrentContext","eglGetCurrentDisplay","eglGetCurrentSurface","eglMakeCurrent","eglCreatePbufferSurface","eglCreateWindowSurface","eglDestroySurface","eglQuerySurface","eglSurfaceAttrib","eglSwapInterval","eglSwapBuffers","eglWaitClient","eglWaitGL","eglWaitNative","eglReleaseThread","eglGetProcAddress","eglBindTexImage","eglReleaseTexImage","eglCopyBuffers"})if(auto p=::dlsym(lib,name))s.emplace(name,p);
#ifdef SUBWAY_MEDIA
 extern void ss_display_imports(std::unordered_map<std::string,void*>&);ss_display_imports(s);
#endif
 linker::load_library("libEGL.so",s);
}
