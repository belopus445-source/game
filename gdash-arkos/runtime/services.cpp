#include <mcpelauncher/linker.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
static int log_write(int,const char* tag,const char* msg){return fprintf(stderr,"%s: %s\n",tag?tag:"GD",msg?msg:"");}
static int log_vprint(int,const char* tag,const char* fmt,va_list ap){fprintf(stderr,"%s: ",tag?tag:"GD");int n=vfprintf(stderr,fmt,ap);fputc('\n',stderr);return n;}
static int log_print(int p,const char* t,const char* f,...){va_list a;va_start(a,f);int n=log_vprint(p,t,f,a);va_end(a);return n;}
static void log_assert(const char* test,const char* tag,const char* fmt,...){if(fmt){va_list a;va_start(a,fmt);log_vprint(7,tag,fmt,a);va_end(a);}else log_write(7,tag,test);abort();}
template<class T> static int isnan_abi(T x){return __builtin_isnan(x);}
template<class T> static int isinf_abi(T x){return __builtin_isinf_sign(x);}
template<class T> static int finite_abi(T x){return __builtin_isfinite(x);}
void init_services(){
 linker::load_library("liblog.so",{{"__android_log_print",(void*)log_print},{"__android_log_vprint",(void*)log_vprint},{"__android_log_write",(void*)log_write},{"__android_log_assert",(void*)log_assert}});
 std::unordered_map<std::string,void*> math;
 void* lib=::dlopen("libm.so.6",RTLD_NOW|RTLD_LOCAL);
 // Only scalar C math functions with compatible AArch64 calling conventions.
 for(auto name:{"acos","acosh","asin","asinh","atan","atan2","atanh","cbrt","ceil","copysign","cos","cosh","erf","erfc","exp","exp2","expm1","fabs","fdim","floor","fma","fmax","fmin","fmod","frexp","hypot","ldexp","lgamma","llrint","llround","log","log10","log1p","log2","logb","lrint","lround","modf","nan","nearbyint","nextafter","pow","remainder","remquo","rint","round","scalbn","sin","sincos","sinh","sqrt","tan","tanh","tgamma","trunc"})
 for(auto suffix:{"","f","l"}){std::string s=std::string(name)+suffix;if(lib)if(void* ptr=::dlsym(lib,s.c_str()))math.emplace(s,ptr);}
 math.emplace("__isnanf",(void*)isnan_abi<float>); math.emplace("__isnan",(void*)isnan_abi<double>);
 math.emplace("__isinff",(void*)isinf_abi<float>); math.emplace("__isinf",(void*)isinf_abi<double>);
 math.emplace("__isfinitef",(void*)finite_abi<float>); math.emplace("__isfinite",(void*)finite_abi<double>);
 linker::load_library("libm.so",math);
 // Android system libstdc++ is the small ABI runtime, NOT the GNU STL.
 // Do not forward STL containers, strings, or exception implementation details.
 std::unordered_map<std::string,void*> cxx;
 for(auto n:{"_Znwm","_Znam","_ZdlPv","_ZdaPv","_ZdlPvm","_ZdaPvm","__cxa_guard_acquire","__cxa_guard_release","__cxa_guard_abort","__cxa_pure_virtual"})
   if(void* p=::dlsym(RTLD_DEFAULT,n))cxx.emplace(n,p);
 linker::load_library("libstdc++.so",cxx);
 std::unordered_map<std::string,void*> zlib;void* z=::dlopen("libz.so.1",RTLD_NOW|RTLD_LOCAL);
 for(auto n:{"crc32","adler32","compress","compress2","compressBound","uncompress","inflate","inflateInit_","inflateInit2_","inflateEnd","inflateReset","deflate","deflateInit_","deflateInit2_","deflateEnd","deflateReset","zlibVersion","gzopen","gzclose","gzread","gzwrite"})
   if(z)if(void* p=::dlsym(z,n))zlib.emplace(n,p);
 linker::load_library("libz.so",zlib);
}
