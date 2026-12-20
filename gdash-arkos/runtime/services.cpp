#include <mcpelauncher/linker.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
static int log_write(int,const char* tag,const char* msg){return fprintf(stderr,"%s: %s\n",tag?tag:"GD",msg?msg:"");}
static int log_vprint(int,const char* tag,const char* fmt,va_list ap){fprintf(stderr,"%s: ",tag?tag:"GD");int n=vfprintf(stderr,fmt,ap);fputc('\n',stderr);return n;}
static int log_print(int p,const char* t,const char* f,...){va_list a;va_start(a,f);int n=log_vprint(p,t,f,a);va_end(a);return n;}
static void log_assert(const char* test,const char* tag,const char* fmt,...){if(fmt){va_list a;va_start(a,fmt);log_vprint(7,tag,fmt,a);va_end(a);}else log_write(7,tag,test);abort();}
void init_services(){
 linker::load_library("liblog.so",{{"__android_log_print",(void*)log_print},{"__android_log_vprint",(void*)log_vprint},{"__android_log_write",(void*)log_write},{"__android_log_assert",(void*)log_assert}});
 std::unordered_map<std::string,void*> math;
 void* lib=::dlopen("libm.so.6",RTLD_NOW|RTLD_LOCAL);
 // Only scalar C math functions with compatible AArch64 calling conventions.
 for(auto name:{"acos","acosh","asin","asinh","atan","atan2","atanh","cbrt","ceil","copysign","cos","cosh","erf","erfc","exp","exp2","expm1","fabs","fdim","floor","fma","fmax","fmin","fmod","frexp","hypot","ldexp","lgamma","llrint","llround","log","log10","log1p","log2","logb","lrint","lround","modf","nan","nearbyint","nextafter","pow","remainder","remquo","rint","round","scalbn","sin","sincos","sinh","sqrt","tan","tanh","tgamma","trunc"})
 for(auto suffix:{"","f","l"}){std::string s=std::string(name)+suffix;if(lib)if(void* ptr=::dlsym(lib,s.c_str()))math.emplace(s,ptr);}
 linker::load_library("libm.so",math);
}
