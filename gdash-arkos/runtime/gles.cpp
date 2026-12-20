#include <mcpelauncher/linker.h>
void init_gles_imports(){
 std::unordered_map<std::string,void*> symbols;
 void* gles=::dlopen("libGLESv2.so.2",RTLD_NOW|RTLD_LOCAL);
 if(!gles)return;
 #define GD_GLES(n) if(void* p=::dlsym(gles,#n))symbols.emplace(#n,p);
 #include "gles-names.inc"
 #undef GD_GLES
 linker::load_library("libGLESv2.so",symbols);
}
