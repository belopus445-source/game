// ARM64 NDK asset API backed by immutable, unpacked APK resources.
#include <cstdio>
#include <cstring>
#include <vector>
#include <filesystem>
#include <memory>
#include <algorithm>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
namespace fs=std::filesystem;
namespace {
fs::path base;
struct Asset {int fd;off_t length;std::vector<char> bytes;~Asset(){close(fd);}};
struct Dir {std::vector<std::string> names;size_t index=0;};
fs::path path(const char* name){if(!name)return {};fs::path rel(name);if(rel.is_absolute())return {};for(auto& part:rel)if(part=="..")return {};return base/rel;}
}
void ss_asset_root(const char* root){base=root;}
extern "C" {
void* AAssetManager_fromJava(void*,void* obj){return obj?&base:nullptr;}
Asset* AAssetManager_open(void* manager,const char* name,int){auto p=path(name);if(!manager||p.empty())return nullptr;int fd=open(p.c_str(),O_RDONLY|O_CLOEXEC);if(fd<0)return nullptr;struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)){close(fd);return nullptr;}return new Asset{fd,st.st_size,{}};}
void AAsset_close(Asset* a){delete a;}
int AAsset_read(Asset* a,void* buf,size_t n){return read(a->fd,buf,std::min(n,size_t(INT32_MAX)));}
off_t AAsset_seek64(Asset* a,off_t off,int how){return lseek(a->fd,off,how);}
off_t AAsset_seek(Asset* a,off_t off,int how){return AAsset_seek64(a,off,how);}
off_t AAsset_getLength64(Asset* a){return a->length;}
off_t AAsset_getLength(Asset* a){return a->length;}
off_t AAsset_getRemainingLength64(Asset* a){return a->length-lseek(a->fd,0,SEEK_CUR);}
off_t AAsset_getRemainingLength(Asset* a){return AAsset_getRemainingLength64(a);}
const void* AAsset_getBuffer(Asset* a){if(a->bytes.empty()){a->bytes.resize(std::max<off_t>(1,a->length));off_t off=0;while(off<a->length){auto n=pread(a->fd,a->bytes.data()+off,a->length-off,off);if(n<=0){a->bytes.clear();return nullptr;}off+=n;}}return a->bytes.data();}
int AAsset_openFileDescriptor64(Asset* a,off_t* start,off_t* length){*start=0;*length=a->length;return fcntl(a->fd,F_DUPFD_CLOEXEC,0);}
int AAsset_openFileDescriptor(Asset* a,off_t* start,off_t* length){return AAsset_openFileDescriptor64(a,start,length);}
Dir* AAssetManager_openDir(void* manager,const char* name){auto p=path(name);std::error_code ec;if(!manager||p.empty()||!fs::is_directory(p,ec))return nullptr;auto d=std::make_unique<Dir>();for(auto& entry:fs::directory_iterator(p,ec))if(entry.is_regular_file(ec))d->names.push_back(entry.path().filename().string());std::sort(d->names.begin(),d->names.end());return d.release();}
const char* AAssetDir_getNextFileName(Dir* d){return d->index<d->names.size()?d->names[d->index++].c_str():nullptr;}
void AAssetDir_rewind(Dir* d){d->index=0;}
void AAssetDir_close(Dir* d){delete d;}
}
#ifndef SS_ASSET_TEST
#include <mcpelauncher/linker.h>
void ss_android(const char* root){ss_asset_root(root);std::unordered_map<std::string,void*> s;
#define ADD(f) s.emplace(#f,(void*)f)
ADD(AAssetManager_fromJava);ADD(AAssetManager_open);ADD(AAsset_read);ADD(AAsset_close);ADD(AAsset_seek);ADD(AAsset_seek64);ADD(AAsset_getLength);ADD(AAsset_getLength64);ADD(AAsset_getRemainingLength);ADD(AAsset_getRemainingLength64);ADD(AAsset_getBuffer);ADD(AAsset_openFileDescriptor);ADD(AAsset_openFileDescriptor64);ADD(AAssetManager_openDir);ADD(AAssetDir_getNextFileName);ADD(AAssetDir_rewind);ADD(AAssetDir_close);
#undef ADD
extern void ss_android_platform(std::unordered_map<std::string,void*>&);ss_android_platform(s);
linker::load_library("libandroid.so",s);}
#endif
