#include <mcpelauncher/linker.h>
#include <libc_shim.h>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <grp.h>
#include <pwd.h>
#include <sys/stat.h>
#include <cstdlib>
static mode_t ss_umask_chk(mode_t mode){if((mode & 0777)!=mode){std::fputs("umask: invalid permission mask\n",stderr);std::abort();}return umask(mode);}
#include <semaphore.h>
#include <cerrno>
// Pinned libc-shim selects inline host storage when it fits its LP64
// semaphore wrapper (one pointer and four 64-bit words).
static_assert(sizeof(void*)==8 && sizeof(sem_t)<=sizeof(void*)+4*sizeof(int64_t));
extern "C" int gd_sigsetjmp(void*,int);
extern "C" void gd_siglongjmp(void*,int);
static int gd_signbit(double x){return __builtin_signbit(x);}
#include <vector>
#include <filesystem>
#include <unordered_map>
void init_services();
extern "C" const char* path_save(void);
void game_paths();int play(void*,void*,const char*,bool);
void init_gles_imports();
void ss_android(const char*); void ss_egl();
using Symbols=std::unordered_map<std::string,void*>;
void gd_signals(Symbols&);
static int add(int a,int b){return a+b;}
static void* load(const char* path){
    void* h=linker::dlopen(path,RTLD_NOW|RTLD_GLOBAL);
    if(!h) std::fprintf(stderr,"%s: %s\n",path,linker::dlerror());
    return h;
}
int main(int argc,char** argv){
    if(argc!=3){std::fprintf(stderr,"gd-load --test fixture.so | --libraries game-directory\n");return 2;}
#ifdef SUBWAY_MEDIA
    if(!strcmp(argv[1],"--subway-display-test")){extern int ss_display_check();return ss_display_check();}
#endif
    linker::init();
    if(!std::strcmp(argv[1],"--test")){
        linker::load_library("libgdtest.so",{{"gd_test_add",(void*)add}});
        auto h=load(argv[2]); if(!h)return 1;
        auto result=(int(*)())linker::dlsym(h,"gd_fixture_result");
        return !result||result()!=42;
    }
    bool smoke=!std::strcmp(argv[1],"--frames"),run=smoke||!std::strcmp(argv[1],"--play");bool ssplayer=!std::strcmp(argv[1],"--subway-player");bool ssboot=ssplayer||!std::strcmp(argv[1],"--subway-jni");bool plugins=!std::strcmp(argv[1],"--subway-plugins");bool subway=plugins||ssboot||!std::strcmp(argv[1],"--subway-libs");bool wkplay=!strcmp(argv[1],"--wall-frames");bool wklive=!strcmp(argv[1],"--wall-play");bool wall=wkplay||wklive||!strcmp(argv[1],"--wall-library");if(!wall&&!subway&&!run&&std::strcmp(argv[1],"--libraries"))return 2;
    auto root=std::filesystem::absolute(argv[2]);
    if(run){game_paths();shim::rewrite_filesystem_access.emplace_back("/data/data/com.robtopx.geometryjump/",std::string(path_save())+"/");shim::rewrite_filesystem_access.emplace_back("file:///android_asset/",(root/"assets").string()+"/");}
    linker::update_LD_LIBRARY_PATH(root.c_str());
    init_services(); init_gles_imports();
    Symbols c;for(auto& s:shim::get_shimmed_symbols())c.emplace(s.name,s.value);
    c.emplace("initgroups",(void*)::initgroups);
    c.emplace("getpwuid",(void*)::getpwuid); c.emplace("memrchr",::dlsym(RTLD_DEFAULT,"memrchr"));
    c.emplace("sigsetjmp",(void*)gd_sigsetjmp);c.emplace("siglongjmp",(void*)gd_siglongjmp);c.emplace("__signbit",(void*)gd_signbit);
    if(subway){c.emplace("sem_getvalue",(void*)::sem_getvalue);c.emplace("__umask_chk",(void*)ss_umask_chk);}
    if(subway)for(auto n:{"inotify_init","inotify_init1","inotify_add_watch","inotify_rm_watch","div","futimens","flock","lldiv","ptrace","sigaltstack","statfs","strcasestr"})if(auto fn=::dlsym(RTLD_DEFAULT,n))c.emplace(n,fn);
    if(wall){c.emplace("__umask_chk",(void*)ss_umask_chk);for(auto n:{"__readlink_chk","statfs","fstatfs","posix_fadvise"})if(auto fn=::dlsym(RTLD_DEFAULT,n))c.emplace(n,fn); }
    gd_signals(c);
    linker::load_library("libc.so",c);
    if(subway){
        // Test using the same sem_init ABI that the game sees, not a host-only object.
        alignas(sem_t) unsigned char sem[40]{};int count=-1;
        void* h=linker::dlopen("libc.so",RTLD_NOW);if(!h)return 1;
        auto init=(int(*)(void*,int,unsigned))linker::dlsym(h,"sem_init");
        auto get=(int(*)(void*,int*))linker::dlsym(h,"sem_getvalue");
        auto destroy=(int(*)(void*))linker::dlsym(h,"sem_destroy");
        if(!init||!get||!destroy||init(sem,0,1)||get(sem,&count)||count!=1||destroy(sem))return 1;
    }
    if(subway){
        ss_android((root/"assets").c_str());ss_egl();
#ifdef SUBWAY_MEDIA
        extern void ss_media();ss_media();
#endif
        void* modules[3]={};int index=0;
        for(auto name:{"libmain.so","libunity.so","libil2cpp.so"}){
            if(strcmp(name,"libmain.so")){
                std::ifstream list(root/(std::string(name)+".imports"));std::vector<void*> handles;
                for(auto provider:{"libmain.so","libandroid.so","libmediandk.so","libEGL.so","liblog.so","libm.so","libdl.so","libz.so","libc.so"})if(auto h=linker::dlopen(provider,RTLD_NOW))handles.push_back(h);
                std::string symbol;while(list>>symbol){bool present=false;for(auto h:handles)if(linker::dlsym(h,symbol.c_str())){present=true;break;}if(!present)fprintf(stderr,"MISSING %s\n",symbol.c_str());}
            }
            if(!(modules[index++]=load((root/name).c_str())))return 1;
            fprintf(stderr,"Loaded %s\n",name);
        }
#ifdef SUBWAY_MEDIA
        if(plugins)return load((root/"libFirebaseCppApp-12_10_1.so").c_str())?0:1;
        if(ssboot){extern int ss_jni(void*,void*,void*);extern int ss_player(const char*);int rc=ss_jni(modules[0],modules[1],modules[2]);return !rc&&ssplayer?ss_player(root.c_str()):rc;}
#endif
        return ssboot?2:0;
    }
    if(wall){std::ifstream imports(root/"imports");std::vector<void*> providers;for(auto name:{"libc.so","libm.so","liblog.so","libGLESv2.so","libdl.so"})if(auto h=linker::dlopen(name,RTLD_NOW))providers.push_back(h);std::string n;while(imports>>n){bool found=false;for(auto h:providers)if(linker::dlsym(h,n.c_str())){found=true;break;}if(!found)fprintf(stderr,"MISSING %s\n",n.c_str());}auto h=load((root/"libKumoGame.so").c_str());if(!h)return 1;extern int wk_frames(void*,const std::filesystem::path&,bool);return wkplay||wklive?wk_frames(h,root,wkplay):0;}
    auto fmod=load((root/"libfmod.so").c_str());if(!fmod)return 1;
    // Optional CI diagnostics: report the full set of unresolved strong imports,
    // not just the first failure from the Android linker.
    std::ifstream imports(root/"cocos-imports.txt");
    if(imports){std::vector<void*> providers={fmod};
        for(auto name:{"libc.so","libm.so","libstdc++.so","liblog.so","libGLESv2.so","libdl.so","libz.so"})
            if(auto h=linker::dlopen(name,RTLD_NOW))providers.push_back(h);
        std::string sym;while(imports>>sym){bool found=false;
            for(auto h:providers)if(linker::dlsym(h,sym.c_str())){found=true;break;}
            if(!found)std::fprintf(stderr,"MISSING %s\n",sym.c_str());
        }
    }
    auto game=load((root/"libcocos2dcpp.so").c_str()); if(!game)return 1;
    for(auto sym:{"Java_org_cocos2dx_lib_Cocos2dxRenderer_nativeInit","Java_org_cocos2dx_lib_Cocos2dxRenderer_nativeRender"})
        if(!linker::dlsym(game,sym)){std::fprintf(stderr,"Missing %s\n",sym);return 1;}
    if(run)return play(game,fmod,((root/"assets").string()+"/").c_str(),smoke);
    std::puts("Game exports resolved (no JNI or frame yet)");return 0;
}
