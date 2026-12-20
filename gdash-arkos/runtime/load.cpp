#include <mcpelauncher/linker.h>
#include <libc_shim.h>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <unordered_map>
void init_services();
void init_gles_imports();
using Symbols=std::unordered_map<std::string,void*>;
static int add(int a,int b){return a+b;}
static void* load(const char* path){
    void* h=linker::dlopen(path,RTLD_NOW|RTLD_GLOBAL);
    if(!h) std::fprintf(stderr,"%s: %s\n",path,linker::dlerror());
    return h;
}
int main(int argc,char** argv){
    if(argc!=3){std::fprintf(stderr,"gd-load --test fixture.so | --libraries game-directory\n");return 2;}
    linker::init();
    if(!std::strcmp(argv[1],"--test")){
        linker::load_library("libgdtest.so",{{"gd_test_add",(void*)add}});
        auto h=load(argv[2]); if(!h)return 1;
        auto result=(int(*)())linker::dlsym(h,"gd_fixture_result");
        return !result||result()!=42;
    }
    if(std::strcmp(argv[1],"--libraries"))return 2;
    auto root=std::filesystem::absolute(argv[2]);
    linker::update_LD_LIBRARY_PATH(root.c_str());
    init_services(); init_gles_imports();
    Symbols c;for(auto& s:shim::get_shimmed_symbols())c.emplace(s.name,s.value);
    linker::load_library("libc.so",c);
    if(!load((root/"libfmod.so").c_str()))return 1;
    auto game=load((root/"libcocos2dcpp.so").c_str()); if(!game)return 1;
    for(auto sym:{"Java_org_cocos2dx_lib_Cocos2dxRenderer_nativeInit","Java_org_cocos2dx_lib_Cocos2dxRenderer_nativeRender"})
        if(!linker::dlsym(game,sym)){std::fprintf(stderr,"Missing %s\n",sym);return 1;}
    std::puts("Game exports resolved (no JNI or frame yet)");return 0;
}
