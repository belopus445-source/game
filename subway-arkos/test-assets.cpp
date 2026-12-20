#define SS_ASSET_TEST
#include "assets.cpp"
#include <cassert>
int main(int argc,char**argv){assert(argc==2);ss_asset_root(argv[1]);auto m=AAssetManager_fromJava(nullptr,argv);assert(!AAssetManager_open(m,"../wrong",0));auto a=AAssetManager_open(m,"bin/Data/boot.config",0);assert(a&&a->length>1);char c;assert(AAsset_read(a,&c,1)==1);auto b=(const char*)AAsset_getBuffer(a);assert(b&&b[0]==c);assert(AAsset_getRemainingLength(a)==a->length-1);assert(AAsset_seek64(a,0,SEEK_SET)==0);AAsset_close(a);auto d=AAssetManager_openDir(m,"bin/Data");assert(d);bool found=false;while(auto name=AAssetDir_getNextFileName(d))found|=!strcmp(name,"boot.config");AAssetDir_close(d);assert(found);}
