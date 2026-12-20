#define SS_MEDIA_TEST
#include "media.cpp"
#include <cassert>
int main(int argc,char** argv){assert(argc==2);auto* e=AMediaExtractor_new();assert(!AMediaExtractor_setDataSource(e,argv[1]));assert(AMediaExtractor_getTrackCount(e)==1);auto f=AMediaExtractor_getTrackFormat(e,0);int32_t sr=0;assert(AMediaFormat_getInt32(f,"sample-rate",&sr)&&sr==8000);assert(!AMediaExtractor_selectTrack(e,0));uint8_t buf[8192];assert(AMediaExtractor_readSampleData(e,buf,sizeof buf)>0);assert(AMediaExtractor_getSampleTime(e)==0);AMediaFormat_delete(f);AMediaExtractor_delete(e);}
