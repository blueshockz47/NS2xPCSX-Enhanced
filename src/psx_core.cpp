// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_core.h"
#include "psx_cheats.h"
extern "C" char CdromId[10];
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <map>
#include <utility>
namespace psx {
namespace {
constexpr unsigned maxW=1024,maxH=1024;
constexpr size_t maxAudio=32768, maxState=32*1024*1024;
Picture frame;
std::vector<int16_t> sound;
std::string sys,saveDir;
std::map<std::string,std::string> opts;
retro_pixel_format px=RETRO_PIXEL_FORMAT_0RGB1555;
double frameRate=60.0,sampleRate=44100.0;
bool loaded=false,inited=false;
std::array<Pad,2> inputs{};
void coreLog(retro_log_level,const char*, ...){}
void variable(const char* key,const char* values) {
  if(!key||!values)return;
  const char* at=strchr(values,';'); if(!at)return;
  ++at; while(*at==' ')++at;
  const char* end=strchr(at,'|');
  opts.emplace(key,end?std::string(at,end):std::string(at));
}
bool env(unsigned cmd,void* ptr) {
  if(!ptr)return false;
  switch(cmd){
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: *static_cast<const char**>(ptr)=sys.c_str();return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *static_cast<const char**>(ptr)=saveDir.c_str();return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE: *static_cast<bool*>(ptr)=true;return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: static_cast<retro_log_callback*>(ptr)->log=coreLog;return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
      auto* v=static_cast<retro_variable*>(ptr);
      if(!v->key)return false;
      auto it=opts.find(v->key);v->value=it==opts.end()?nullptr:it->second.c_str();return it!=opts.end();
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *static_cast<bool*>(ptr)=false;return true;
    case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION: *static_cast<unsigned*>(ptr)=0;return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES:{
      const auto* v=static_cast<const retro_variable*>(ptr);
      for(unsigned i=0;i<512&&v[i].key;++i)variable(v[i].key,v[i].value);
      return true;
    }
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:{
      const auto format=*static_cast<const retro_pixel_format*>(ptr);
      if(format!=RETRO_PIXEL_FORMAT_RGB565&&format!=RETRO_PIXEL_FORMAT_XRGB8888&&format!=RETRO_PIXEL_FORMAT_0RGB1555)return false;
      px=format;return true;
    }
    case RETRO_ENVIRONMENT_SET_GEOMETRY:
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
    case RETRO_ENVIRONMENT_SET_PERFORMANCE_LEVEL: return true;
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:{
      const auto& av=*static_cast<const retro_system_av_info*>(ptr);
      if(av.timing.fps>=40&&av.timing.fps<=120)frameRate=av.timing.fps;
      if(av.timing.sample_rate>=32000&&av.timing.sample_rate<=96000)sampleRate=av.timing.sample_rate;
      return true;
    }
    case RETRO_ENVIRONMENT_GET_AUDIO_VIDEO_ENABLE: *static_cast<unsigned*>(ptr)=3;return true;
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS: return true;
    default: return false;
  }
}
unsigned expand5(unsigned n){return (n<<3)|(n>>2);}
unsigned expand6(unsigned n){return (n<<2)|(n>>4);}
void video(const void* data,unsigned w,unsigned h,size_t pitch) {
  if(!data||data==RETRO_HW_FRAME_BUFFER_VALID||!w||!h||w>maxW||h>maxH)return;
  const size_t bpp=px==RETRO_PIXEL_FORMAT_XRGB8888?4:2;
  if(pitch<w*bpp||pitch>8192)return;
  frame.pixels.resize(static_cast<size_t>(w)*h);frame.w=w;frame.h=h;
  const auto* source=static_cast<const uint8_t*>(data);
  for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){
    const auto* src=source+y*pitch+x*bpp;unsigned r,g,b;
    if(bpp==4){uint32_t v;std::memcpy(&v,src,4);r=(v>>16)&255;g=(v>>8)&255;b=v&255;}
    else {
      uint16_t v;std::memcpy(&v,src,2);
      if(px==RETRO_PIXEL_FORMAT_RGB565){r=expand5((v>>11)&31);g=expand6((v>>5)&63);}
      else{r=expand5((v>>10)&31);g=expand5((v>>5)&31);}
      b=expand5(v&31);
    }
    frame.pixels[y*w+x]=0xff000000u|(b<<16)|(g<<8)|r;
  }
}
void sample(int16_t l,int16_t r) {
 if(sound.size()+2<=maxAudio){sound.push_back(l);sound.push_back(r);}
}
size_t batch(const int16_t* data,size_t n) {
 if(!data)return 0;
 const size_t copy=std::min(n,(maxAudio-sound.size())/2);
 sound.insert(sound.end(),data,data+2*copy);return n;
}
void poll(){}
int16_t inputState(unsigned port,unsigned device,unsigned index,unsigned id) {
 if(port>=inputs.size())return 0;
 const Pad& input=inputs[port];
 if(device==RETRO_DEVICE_JOYPAD){
   if(id==RETRO_DEVICE_ID_JOYPAD_MASK)return static_cast<int16_t>(input.digital);
   if(id<16)return (input.digital>>id)&1u;
 }
 if(device==RETRO_DEVICE_ANALOG&&id<=1&&index<=1)
   return index==0?(id==0?input.lx:input.ly):(id==0?input.rx:input.ry);
 return 0;
}
}
bool open(const std::string& path,const std::string& system,const std::string& save,std::string& error, bool enhanced) {
 close();
 sys=system;saveDir=save;px=RETRO_PIXEL_FORMAT_0RGB1555;frameRate=60;sampleRate=44100;
 opts={{"pcsx_rearmed_drc","disabled"},{"pcsx_rearmed_frameskip_type","disabled"},
       {"pcsx_rearmed_spu_interpolation","simple"},
       {"pcsx_rearmed_nocdaudio","enabled"},{"pcsx_rearmed_noxadecoding","enabled"},
       {"pcsx_rearmed_neon_enhancement_enable",enhanced?"enabled":"disabled"},
       {"pcsx_rearmed_neon_enhancement_no_main","disabled"}};
 frame.pixels.reserve(maxW*maxH);sound.reserve(maxAudio);
 if(retro_api_version()!=RETRO_API_VERSION){error="Incompatible core API";return false;}
 retro_set_environment(env);retro_set_video_refresh(video);retro_set_audio_sample(sample);
 retro_set_audio_sample_batch(batch);retro_set_input_poll(poll);retro_set_input_state(inputState);
 retro_init();inited=true;
 retro_game_info info{};info.path=path.c_str();
 if(!retro_load_game(&info)){error="PS1 core could not open this image. Check the image and BIOS.";close();return false;}
 loaded=true;
 for(unsigned i=0;i<inputs.size();++i)retro_set_controller_port_device(i,RETRO_DEVICE_JOYPAD);
 retro_system_av_info av{};retro_get_system_av_info(&av);
 if(av.timing.fps>=40&&av.timing.fps<=120)frameRate=av.timing.fps;
 if(av.timing.sample_rate>=32000&&av.timing.sample_rate<=96000)sampleRate=av.timing.sample_rate;
 return true;
}
void close(){
 if(loaded){retro_cheat_reset();retro_unload_game();loaded=false;}
 if(inited){retro_deinit();inited=false;}
 frame.w=frame.h=0;frame.pixels.clear();sound.clear();inputs={};opts.clear();
}
bool active(){return loaded;}
std::string discSerial(){return loaded&&CdromId[9]=='\0'?psxcheat::serial(std::string_view(CdromId,9)):std::string();}
void applyCheats(const std::vector<std::string>& codes){
 if(!loaded)return;
 retro_cheat_reset();
 std::vector<uint32_t> writes;
 unsigned i=0;
 for(const auto& code:codes){
   if(i>=psxcheat::maxActive)break;
   if(psxcheat::addresses(code,writes))retro_cheat_set(i++,true,code.c_str());
 }
}
void reset(){if(loaded)retro_reset();}
void tick(Pad p1,Pad p2){inputs={p1,p2};sound.clear();if(loaded)retro_run();}
const Picture& picture(){return frame;}
const std::vector<int16_t>& audio(){return sound;}
double fps(){return frameRate;}
double rate(){return sampleRate;}
uint8_t* memoryCard(){return loaded?static_cast<uint8_t*>(retro_get_memory_data(RETRO_MEMORY_SAVE_RAM)):nullptr;}
size_t memoryCardSize(){return loaded?retro_get_memory_size(RETRO_MEMORY_SAVE_RAM):0;}
bool saveState(std::vector<uint8_t>& out){
 if(!loaded)return false;
 const auto n=retro_serialize_size();if(!n||n>maxState)return false;
 out.resize(n);if(retro_serialize(out.data(),n))return true;out.clear();return false;
}
bool loadState(const std::vector<uint8_t>& bytes){
 return loaded&&!bytes.empty()&&bytes.size()<=maxState&&retro_unserialize(bytes.data(),bytes.size());
}
}
