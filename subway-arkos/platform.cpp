// Non-Java platform services for the R36S, which has no motion sensors.
#include <mcpelauncher/linker.h>
#include <atomic>
#include <cerrno>
#include <cstdint>
#include <poll.h>
#include <sys/eventfd.h>
#include <unistd.h>
namespace {
struct Looper {std::atomic<int> refs{1};int fd=eventfd(0,EFD_NONBLOCK|EFD_CLOEXEC);~Looper(){if(fd>=0)close(fd);}};
void ALooper_acquire(Looper* l){if(l)++l->refs;}
void ALooper_release(Looper* l){if(l&&--l->refs==0)delete l;}
struct Owner {Looper* value=nullptr;~Owner(){ALooper_release(value);}};thread_local Owner thread;
Looper* ALooper_forThread(){return thread.value;}
Looper* ALooper_prepare(int){if(!thread.value){auto l=new Looper;if(l->fd<0){delete l;return nullptr;}thread.value=l;}return thread.value;}
void ALooper_wake(Looper* l){if(l){uint64_t one=1;while(write(l->fd,&one,sizeof one)<0&&errno==EINTR){}}}
int ALooper_pollOnce(int ms,int* fd,int* events,void** data){if(fd)*fd=-1;if(events)*events=0;if(data)*data=nullptr;auto l=thread.value;if(!l)return -4;pollfd p={l->fd,POLLIN,0};int rc=poll(&p,1,ms);if(rc==0)return -3;if(rc<0)return errno==EINTR?-1:-4;uint64_t count;if(read(l->fd,&count,sizeof count)<0&&errno!=EAGAIN)return -4;return -1;}
int sensor_manager;
void* ASensorManager_getInstance(){return &sensor_manager;}int ASensorManager_getSensorList(void*,const void*** sensors){static const void* empty[]={nullptr};if(sensors)*sensors=empty;return 0;}
void* ASensorManager_getDefaultSensor(void*,int){return nullptr;}void* ASensorManager_createEventQueue(void*,Looper*,int,int(*)(int,int,void*),void*){return nullptr;}
int ASensorManager_destroyEventQueue(void*,void*){return -EINVAL;}int ASensorEventQueue_enableSensor(void*,void*){return -EINVAL;}int ASensorEventQueue_disableSensor(void*,void*){return -EINVAL;}int ASensorEventQueue_setEventRate(void*,void*,int){return -EINVAL;}int ASensorEventQueue_hasEvents(void*){return 0;}ssize_t ASensorEventQueue_getEvents(void*,void*,size_t){return 0;}
int ASensor_getMinDelay(void*){return 0;}int ASensor_getType(void*){return -1;}float ASensor_getResolution(void*){return 0;}const char* ASensor_getName(void*){return "";}const char* ASensor_getVendor(void*){return "";}
// Only expose windows explicitly registered by the frontend. Never forward
// arbitrary fake jobjects to Linux EGL as native handles.
struct Window {void* surface;int w,h;std::atomic<int> refs{1};};static Window window{};
void ANativeWindow_acquire(Window* w){if(w==&window)++w->refs;}void ANativeWindow_release(Window* w){if(w==&window)--w->refs;}
Window* ANativeWindow_fromSurface(void*,void* surface){if(!surface||surface!=window.surface)return nullptr;ANativeWindow_acquire(&window);return &window;}
int ANativeWindow_getHeight(Window* w){return w==&window?w->h:-EINVAL;}int ANativeWindow_getWidth(Window* w){return w==&window?w->w:-EINVAL;}
int ANativeWindow_setBuffersGeometry(Window* w,int width,int height,int format){return w==&window&&(!width||width==w->w)&&(!height||height==w->h)&&!format?0:-EINVAL;}
}
void ss_android_platform(std::unordered_map<std::string,void*>& api){
 api.emplace("ALooper_acquire",(void*)ALooper_acquire);
 api.emplace("ALooper_forThread",(void*)ALooper_forThread);
 api.emplace("ALooper_pollOnce",(void*)ALooper_pollOnce);
 api.emplace("ALooper_prepare",(void*)ALooper_prepare);
 api.emplace("ALooper_release",(void*)ALooper_release);
 api.emplace("ALooper_wake",(void*)ALooper_wake);
 api.emplace("ANativeWindow_acquire",(void*)ANativeWindow_acquire);
 api.emplace("ANativeWindow_fromSurface",(void*)ANativeWindow_fromSurface);
 api.emplace("ANativeWindow_getHeight",(void*)ANativeWindow_getHeight);
 api.emplace("ANativeWindow_getWidth",(void*)ANativeWindow_getWidth);
 api.emplace("ANativeWindow_release",(void*)ANativeWindow_release);
 api.emplace("ANativeWindow_setBuffersGeometry",(void*)ANativeWindow_setBuffersGeometry);
 api.emplace("ASensorEventQueue_disableSensor",(void*)ASensorEventQueue_disableSensor);
 api.emplace("ASensorEventQueue_enableSensor",(void*)ASensorEventQueue_enableSensor);
 api.emplace("ASensorEventQueue_getEvents",(void*)ASensorEventQueue_getEvents);
 api.emplace("ASensorEventQueue_hasEvents",(void*)ASensorEventQueue_hasEvents);
 api.emplace("ASensorEventQueue_setEventRate",(void*)ASensorEventQueue_setEventRate);
 api.emplace("ASensorManager_createEventQueue",(void*)ASensorManager_createEventQueue);
 api.emplace("ASensorManager_destroyEventQueue",(void*)ASensorManager_destroyEventQueue);
 api.emplace("ASensorManager_getDefaultSensor",(void*)ASensorManager_getDefaultSensor);
 api.emplace("ASensorManager_getInstance",(void*)ASensorManager_getInstance);
 api.emplace("ASensorManager_getSensorList",(void*)ASensorManager_getSensorList);
 api.emplace("ASensor_getMinDelay",(void*)ASensor_getMinDelay);
 api.emplace("ASensor_getName",(void*)ASensor_getName);
 api.emplace("ASensor_getResolution",(void*)ASensor_getResolution);
 api.emplace("ASensor_getType",(void*)ASensor_getType);
 api.emplace("ASensor_getVendor",(void*)ASensor_getVendor);
}
void* ss_bind_surface(void* java_surface,int w,int h){window.surface=java_surface;window.w=w;window.h=h;return &window;}
