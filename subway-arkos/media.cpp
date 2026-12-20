// NDK extractor backend for offline assets. No network protocols opened here.
#ifndef SS_MEDIA_TEST
#include <mcpelauncher/linker.h>
#endif
extern "C" {
#include <libavformat/avformat.h>
#include <libavutil/mem.h>
}
#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstring>
#include <fcntl.h>
#include <map>
#include <memory>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
namespace {
constexpr int Invalid=-10004,Unsupported=-1010;
struct Source {void *user=nullptr;ssize_t(*read)(void*,int64_t,void*,size_t)=nullptr;ssize_t(*size)(void*)=nullptr;void(*close)(void*)=nullptr;};
struct Format {std::map<std::string,int32_t> ints;std::map<std::string,int64_t> longs;std::string mime;};
struct Extractor {
 AVFormatContext *fmt=nullptr;AVIOContext *io=nullptr;AVPacket *pkt=av_packet_alloc();Source source{};bool custom=false,ready=false;int fd=-1;int64_t pos=0,base=0,len=-1;std::vector<bool> selected;
 ~Extractor(){av_packet_free(&pkt);avformat_close_input(&fmt);if(io){av_freep(&io->buffer);avio_context_free(&io);}if(fd>=0)::close(fd);if(custom&&source.close)source.close(source.user);}
 static int read(void* e,uint8_t* p,int n){auto& s=*static_cast<Extractor*>(e);if(s.len>=0)n=std::min<int64_t>(n,s.len-s.pos);if(n<=0)return AVERROR_EOF;ssize_t r=s.custom?s.source.read(s.source.user,s.pos,p,n):pread(s.fd,p,n,s.base+s.pos);if(r<=0)return r<0?AVERROR(EIO):AVERROR_EOF;if(r>n)return AVERROR(EIO);s.pos+=r;return r;}
 static int64_t seek(void* e,int64_t off,int whence){auto& s=*static_cast<Extractor*>(e);whence&=~AVSEEK_FORCE;if(whence==AVSEEK_SIZE)return s.len;int64_t start=whence==SEEK_SET?0:whence==SEEK_CUR?s.pos:whence==SEEK_END?s.len:-1,next;if(start<0||__builtin_add_overflow(start,off,&next)||next<0||(s.len>=0&&next>s.len))return AVERROR(EINVAL);return s.pos=next;}
 int open(){uint8_t* b=(uint8_t*)av_malloc(32768);if(!b)return Invalid;io=avio_alloc_context(b,32768,0,this,read,nullptr,seek);if(!io){av_free(b);return Invalid;}fmt=avformat_alloc_context();if(!fmt)return Invalid;fmt->pb=io;fmt->flags|=AVFMT_FLAG_CUSTOM_IO;AVDictionary* opts=nullptr;av_dict_set(&opts,"protocol_whitelist","",0);int rc=avformat_open_input(&fmt,nullptr,nullptr,&opts);av_dict_free(&opts);if(rc<0||avformat_find_stream_info(fmt,nullptr)<0)return Unsupported;selected.resize(fmt->nb_streams,false);return 0;}
 bool sample(){if(!fmt||!pkt)return false;while(!ready){if(av_read_frame(fmt,pkt)<0)return false;if(size_t(pkt->stream_index)<selected.size()&&selected[pkt->stream_index])ready=true;else av_packet_unref(pkt);}return true;}
};
Source* AMediaDataSource_new(){return new Source;}
void AMediaDataSource_delete(Source* s){delete s;}
void AMediaDataSource_setUserdata(Source* s,void* p){s->user=p;}
void AMediaDataSource_setClose(Source* s,decltype(Source::close) cb){s->close=cb;}
void AMediaDataSource_setReadAt(Source* s,decltype(Source::read) cb){s->read=cb;}
void AMediaDataSource_setGetSize(Source* s,decltype(Source::size) cb){s->size=cb;}
Extractor* AMediaExtractor_new(){return new Extractor;}
int AMediaExtractor_delete(Extractor* e){delete e;return 0;}
int AMediaExtractor_setDataSourceFd(Extractor* e,int fd,int64_t off,int64_t len){struct stat st;if(!e||e->io||e->fd>=0||off<0||len<0||fstat(fd,&st)||!S_ISREG(st.st_mode)||off>st.st_size)return Invalid;e->fd=fcntl(fd,F_DUPFD_CLOEXEC,0);if(e->fd<0)return Invalid;e->base=off;e->len=std::min<int64_t>(len,st.st_size-off);return e->open();}
int AMediaExtractor_setDataSource(Extractor* e,const char* path){int fd=path?open(path,O_RDONLY|O_CLOEXEC):-1;if(fd<0)return Invalid;int r=AMediaExtractor_setDataSourceFd(e,fd,0,INT64_MAX);close(fd);return r;}
int AMediaExtractor_setDataSourceCustom(Extractor* e,Source* s){if(!s||!s->read||e->io||e->custom)return Invalid;e->custom=true;e->source=*s;if(s->size)e->len=s->size(s->user);return e->open();}
size_t AMediaExtractor_getTrackCount(Extractor* e){return e->selected.size();}
Format* AMediaExtractor_getTrackFormat(Extractor* e,size_t i){if(i>=e->selected.size())return nullptr;auto st=e->fmt->streams[i];auto p=st->codecpar;auto f=new Format;switch(p->codec_id){case AV_CODEC_ID_H264:f->mime="video/avc";break;case AV_CODEC_ID_HEVC:f->mime="video/hevc";break;case AV_CODEC_ID_AAC:f->mime="audio/mp4a-latm";break;default:f->mime="application/octet-stream";}f->ints={{"width",p->width},{"height",p->height},{"sample-rate",p->sample_rate},{"channel-count",p->channels}};if(st->duration!=AV_NOPTS_VALUE)f->longs["durationUs"]=av_rescale_q(st->duration,st->time_base,AV_TIME_BASE_Q);return f;}
int AMediaExtractor_selectTrack(Extractor* e,size_t i){if(i>=e->selected.size())return Invalid;e->selected[i]=true;return 0;}
ssize_t AMediaExtractor_getSampleTrackIndex(Extractor* e){return e->sample()?e->pkt->stream_index:-1;}
int64_t AMediaExtractor_getSampleTime(Extractor* e){if(!e->sample()||e->pkt->pts==AV_NOPTS_VALUE)return -1;return av_rescale_q(e->pkt->pts,e->fmt->streams[e->pkt->stream_index]->time_base,AV_TIME_BASE_Q);}
ssize_t AMediaExtractor_readSampleData(Extractor* e,uint8_t* buf,size_t cap){if(!e->sample()||size_t(e->pkt->size)>cap)return -1;memcpy(buf,e->pkt->data,e->pkt->size);return e->pkt->size;}
bool AMediaExtractor_advance(Extractor* e){if(!e->sample())return false;av_packet_unref(e->pkt);e->ready=false;return e->sample();}
int AMediaExtractor_seekTo(Extractor* e,int64_t us,int mode){if(!e->fmt||av_seek_frame(e->fmt,-1,us,mode==0?AVSEEK_FLAG_BACKWARD:0)<0)return Invalid;av_packet_unref(e->pkt);e->ready=false;return 0;}
int AMediaFormat_delete(Format* f){delete f;return 0;}
bool AMediaFormat_getString(Format* f,const char* k,const char** value){if(strcmp(k,"mime"))return false;*value=f->mime.c_str();return true;}
bool AMediaFormat_getInt32(Format* f,const char* k,int32_t* v){auto it=f->ints.find(k);if(it==f->ints.end())return false;*v=it->second;return true;}
bool AMediaFormat_getInt64(Format* f,const char* k,int64_t* v){auto it=f->longs.find(k);if(it==f->longs.end())return false;*v=it->second;return true;}
bool AMediaFormat_getFloat(Format*,const char*,float*){return false;}
void AMediaFormat_setInt32(Format* f,const char* k,int32_t v){f->ints[k]=v;}
// No Android hardware MediaCodec surface on ArkOS; explicitly report no decoder.
void* AMediaCodec_createDecoderByType(const char*){return nullptr;}
int AMediaCodec_delete(void*){return Invalid;}int AMediaCodec_start(void*){return Invalid;}int AMediaCodec_stop(void*){return Invalid;}int AMediaCodec_flush(void*){return Invalid;}
int AMediaCodec_configure(void*,void*,void*,void*,uint32_t){return Invalid;}int AMediaCodec_setOutputSurface(void*,void*){return Invalid;}
ssize_t AMediaCodec_dequeueInputBuffer(void*,int64_t){return Invalid;}ssize_t AMediaCodec_dequeueOutputBuffer(void*,void*,int64_t){return Invalid;}
uint8_t* AMediaCodec_getInputBuffer(void*,size_t,size_t*){return nullptr;}uint8_t* AMediaCodec_getOutputBuffer(void*,size_t,size_t*){return nullptr;}
Format* AMediaCodec_getOutputFormat(void*){return nullptr;}int AMediaCodec_queueInputBuffer(void*,size_t,off_t,size_t,uint64_t,uint32_t){return Invalid;}int AMediaCodec_releaseOutputBuffer(void*,size_t,bool){return Invalid;}
}
#ifndef SS_MEDIA_TEST
void ss_media(){std::unordered_map<std::string,void*> api;
 api.emplace("AMediaCodec_configure",(void*)AMediaCodec_configure);
 api.emplace("AMediaCodec_createDecoderByType",(void*)AMediaCodec_createDecoderByType);
 api.emplace("AMediaCodec_delete",(void*)AMediaCodec_delete);
 api.emplace("AMediaCodec_dequeueInputBuffer",(void*)AMediaCodec_dequeueInputBuffer);
 api.emplace("AMediaCodec_dequeueOutputBuffer",(void*)AMediaCodec_dequeueOutputBuffer);
 api.emplace("AMediaCodec_flush",(void*)AMediaCodec_flush);
 api.emplace("AMediaCodec_getInputBuffer",(void*)AMediaCodec_getInputBuffer);
 api.emplace("AMediaCodec_getOutputBuffer",(void*)AMediaCodec_getOutputBuffer);
 api.emplace("AMediaCodec_getOutputFormat",(void*)AMediaCodec_getOutputFormat);
 api.emplace("AMediaCodec_queueInputBuffer",(void*)AMediaCodec_queueInputBuffer);
 api.emplace("AMediaCodec_releaseOutputBuffer",(void*)AMediaCodec_releaseOutputBuffer);
 api.emplace("AMediaCodec_setOutputSurface",(void*)AMediaCodec_setOutputSurface);
 api.emplace("AMediaCodec_start",(void*)AMediaCodec_start);
 api.emplace("AMediaCodec_stop",(void*)AMediaCodec_stop);
 api.emplace("AMediaDataSource_delete",(void*)AMediaDataSource_delete);
 api.emplace("AMediaDataSource_new",(void*)AMediaDataSource_new);
 api.emplace("AMediaDataSource_setClose",(void*)AMediaDataSource_setClose);
 api.emplace("AMediaDataSource_setGetSize",(void*)AMediaDataSource_setGetSize);
 api.emplace("AMediaDataSource_setReadAt",(void*)AMediaDataSource_setReadAt);
 api.emplace("AMediaDataSource_setUserdata",(void*)AMediaDataSource_setUserdata);
 api.emplace("AMediaExtractor_advance",(void*)AMediaExtractor_advance);
 api.emplace("AMediaExtractor_delete",(void*)AMediaExtractor_delete);
 api.emplace("AMediaExtractor_getSampleTime",(void*)AMediaExtractor_getSampleTime);
 api.emplace("AMediaExtractor_getSampleTrackIndex",(void*)AMediaExtractor_getSampleTrackIndex);
 api.emplace("AMediaExtractor_getTrackCount",(void*)AMediaExtractor_getTrackCount);
 api.emplace("AMediaExtractor_getTrackFormat",(void*)AMediaExtractor_getTrackFormat);
 api.emplace("AMediaExtractor_new",(void*)AMediaExtractor_new);
 api.emplace("AMediaExtractor_readSampleData",(void*)AMediaExtractor_readSampleData);
 api.emplace("AMediaExtractor_seekTo",(void*)AMediaExtractor_seekTo);
 api.emplace("AMediaExtractor_selectTrack",(void*)AMediaExtractor_selectTrack);
 api.emplace("AMediaExtractor_setDataSource",(void*)AMediaExtractor_setDataSource);
 api.emplace("AMediaExtractor_setDataSourceCustom",(void*)AMediaExtractor_setDataSourceCustom);
 api.emplace("AMediaExtractor_setDataSourceFd",(void*)AMediaExtractor_setDataSourceFd);
 api.emplace("AMediaFormat_delete",(void*)AMediaFormat_delete);
 api.emplace("AMediaFormat_getFloat",(void*)AMediaFormat_getFloat);
 api.emplace("AMediaFormat_getInt32",(void*)AMediaFormat_getInt32);
 api.emplace("AMediaFormat_getInt64",(void*)AMediaFormat_getInt64);
 api.emplace("AMediaFormat_getString",(void*)AMediaFormat_getString);
 api.emplace("AMediaFormat_setInt32",(void*)AMediaFormat_setInt32);
 // NDK exposes these as addresses of const char* globals, not string data.
 static const struct { const char* name;const char* value; } keys[]={
 {"CHANNEL_COUNT","channel-count"},{"SAMPLE_RATE","sample-rate"},{"DURATION","durationUs"},{"MIME","mime"},{"WIDTH","width"},{"HEIGHT","height"},{"FRAME_RATE","frame-rate"},{"BIT_RATE","bitrate"},{"COLOR_FORMAT","color-format"},{"MAX_INPUT_SIZE","max-input-size"},{"ROTATION","rotation-degrees"},{"STRIDE","stride"},{"SLICE_HEIGHT","slice-height"},{"LANGUAGE","language"},{"AAC_PROFILE","aac-profile"},{"PCM_ENCODING","pcm-encoding"}};
 for(auto& k:keys)api.emplace(std::string("AMEDIAFORMAT_KEY_")+k.name,(void*)&k.value);
 linker::load_library("libmediandk.so",api);
}
#endif
