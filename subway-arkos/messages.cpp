// Deliver Android Handler.Callback messages and Choreographer.FrameCallback
// events on a single worker (never inline in nativeRender / sendToTarget).
#include <chrono>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <strings.h>
#include <map>
#include <mutex>
#include <queue>
#include <pthread.h>
#include <string>
#include <thread>
extern "C" {
#include "jni_fake.h"
}
using Clock=std::chrono::steady_clock;
extern void* ss_native(const char*,const char*,const char*);
extern std::string ss_class(void*);
namespace {
struct Obj {std::string type,name;void *ref=nullptr,*iface=nullptr;long long value=0;};
std::mutex mu;std::map<void*,Obj> objects;void* choreographer;void* mainLooper;
void* make(Obj o){auto h=jni_make_object(o.type.c_str());objects.emplace(h,std::move(o));return h;}
Obj get(void* h){auto it=objects.find(h);return it==objects.end()?Obj{}:it->second;}
using Call=void*(*)(void*,void*,long long,void*,void*,void*);
void dispatch(void* proxy,void* argument,const char* method,const char* signature){
 Obj p;void* reflected;{std::lock_guard<std::mutex> lock(mu);p=get(proxy);if(p.type!="proxy"){fprintf(stderr,"Event: missing proxy for %s\n",method);return;}auto t=*static_cast<void***>(fake_env); const char* owner=!strcmp(method,"doFrame")?"android/view/Choreographer$FrameCallback":"android/os/Handler$Callback";int count=((int(*)(void*,void*))t[171])(fake_env,p.ref);for(int i=0;i<count;i++){void* candidate=((void*(*)(void*,void*,int))t[173])(fake_env,p.ref,i);if(ss_class(candidate)==owner){p.iface=candidate;break;}}fprintf(stderr,"Event: dispatch %s %s\n",ss_class(p.iface).c_str(),method);reflected=make({"method",method,p.iface});}
 auto t=*static_cast<void***>(fake_env);auto id=((void*(*)(void*,void*,const char*,const char*))t[33])(fake_env,p.iface,method,signature);{std::lock_guard<std::mutex> lock(mu);objects.at(reflected).iface=id;}
 auto arr=((void*(*)(void*,int,void*,void*))t[172])(fake_env,1,nullptr,argument);
 auto invoke=(Call)ss_native("bitter/jnibridge/JNIBridge","invoke","(JLjava/lang/Class;Ljava/lang/reflect/Method;[Ljava/lang/Object;)Ljava/lang/Object;");if(invoke){invoke(fake_env,nullptr,p.value,p.iface,reflected,arr);if(method==std::string("handleMessage"))fprintf(stderr,"Event: handleMessage returned\n");}
}
struct Event {Clock::time_point at;void* target;void* arg;bool frame;bool operator<(const Event& x)const{return at>x.at;}};
struct Queue {std::mutex m;std::condition_variable cv;std::priority_queue<Event> q;bool stop=false;std::thread worker;
 Queue():worker([this]{loop();}){} ~Queue(){ {std::lock_guard<std::mutex> l(m);stop=true;}cv.notify_all();worker.join();}
 void loop(){pthread_setname_np(pthread_self(),"SSHandler");std::unique_lock<std::mutex> l(m);while(!stop){if(q.empty()){cv.wait(l);continue;}auto e=q.top();if(Clock::now()<e.at){cv.wait_until(l,e.at);continue;}q.pop();l.unlock();if(e.frame){auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch()).count();{std::lock_guard<std::mutex> k(mu);e.arg=make({"long","",nullptr,nullptr,ns});}dispatch(e.target,e.arg,"doFrame","(J)V");}else dispatch(e.target,e.arg,"handleMessage","(Landroid/os/Message;)Z");l.lock();}}
 void push(Event e){{std::lock_guard<std::mutex> l(m);q.push(e);}cv.notify_one();}};
Queue& queue(){static Queue q;return q;}
}
extern "C" int ss_new_object(void* cls,const char* sig,va_list* args,void** out){auto c=ss_class(cls);if(std::getenv("SS_CAPTURE_STALL"))fprintf(stderr,"Event: new %s %s\n",c.c_str(),sig);std::lock_guard<std::mutex> l(mu);
 if(c=="java/lang/String" && !strcmp(sig,"()V")){*out=jni_make_string("");return 1;}
 if(c=="java/lang/String" && !strcmp(sig,"([BLjava/lang/String;)V")){
  void* arr=va_arg(*args,void*);const char* enc=jni_string_utf(va_arg(*args,void*));if(!arr||!enc||strcasecmp(enc,"UTF-8"))return 0;
  auto t=*static_cast<void***>(fake_env);int len=((int(*)(void*,void*))t[171])(fake_env,arr);if(len<0||len>(1<<20))return 0;std::string bytes(len,'\0');
  ((void(*)(void*,void*,int,int,void*))t[200])(fake_env,arr,0,len,bytes.data());*out=jni_make_string(bytes.c_str());return 1;}
 if(c=="android/os/HandlerThread"){*out=make({"thread"});return 1;}
 if(c=="android/os/Handler"&&std::string(sig)=="(Landroid/os/Looper;Landroid/os/Handler$Callback;)V"){(void)va_arg(*args,void*);auto proxy=va_arg(*args,void*);*out=make({"handler","",proxy});return 1;}return 0;}
int ss_message_object(void* receiver,const std::string& n,va_list* args,void** out){std::lock_guard<std::mutex> l(mu);auto o=get(receiver);
 if(n=="newInterfaceProxy"&&args){long long value=va_arg(*args,long long);void* array=va_arg(*args,void*);auto t=*static_cast<void***>(fake_env);void* iface=((void*(*)(void*,void*,int))t[173])(fake_env,array,0);*out=make({"proxy","",array,iface,value});return 1;}
 if(n=="getLooper"||n=="getMainLooper"){if(!mainLooper)mainLooper=make({"looper"});*out=mainLooper;return 1;}
 if(n=="obtainMessage"&&args&&o.type=="handler"){*out=make({"message","",o.ref,nullptr,va_arg(*args,int)});return 1;}
 if(n=="getInstance" && ss_class(receiver)=="android/view/Choreographer"){if(!choreographer)choreographer=make({"choreographer"});*out=choreographer;return 1;}
 if(n=="toString" && o.type=="method"){
  if(o.name=="handleMessage")*out=jni_make_string("public abstract boolean android.os.Handler$Callback.handleMessage(android.os.Message)");
  else if(o.name=="doFrame")*out=jni_make_string("public abstract void android.view.Choreographer$FrameCallback.doFrame(long)");else return 0;
  return 1;}
 if(n=="getName" && o.type=="method"){*out=jni_make_string(o.name.c_str());return 1;}
 if(n=="getDeclaringClass" && o.type=="method"){*out=o.ref;return 1;}return 0;}
extern "C" int ss_event_void(void* receiver,const char* name,va_list* args){std::string n=name;std::lock_guard<std::mutex> l(mu);auto o=get(receiver);if(n=="sendToTarget")fprintf(stderr,"Event: sendToTarget %s\n",o.type.c_str());if(n=="sendToTarget"&&o.type=="message"){queue().push({Clock::now(),o.ref,receiver,false});return 1;}if(n=="postFrameCallback"&&o.type=="choreographer"){queue().push({Clock::now()+std::chrono::milliseconds(16),va_arg(*args,void*),nullptr,true});return 1;}return 0;}
extern "C" int ss_event_num(void* receiver,const char* name,long long* out){std::lock_guard<std::mutex> l(mu);auto o=get(receiver);std::string n=name;if(n=="what"&&o.type=="message"){fprintf(stderr,"Event: read message.what=%lld\n",o.value);*out=o.value;return 1;}if(n=="longValue"&&o.type=="long"){*out=o.value;return 1;}if(n=="nanoTime"){*out=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch()).count();return 1;}return 0;}
void ss_events_init(){auto t=*static_cast<void***>(fake_env);t[24]=(void*)+[](void*,void* a,void* b)->unsigned char{return a==b;};t[7]=(void*)+[](void*,void* m)->void*{std::lock_guard<std::mutex> l(mu);return get(m).iface;};}
