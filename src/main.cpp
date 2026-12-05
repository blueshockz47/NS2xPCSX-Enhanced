// SPDX-License-Identifier: GPL-2.0-or-later
#include <switch.h>
#include "psx_smb.h"
#include "psx_core.h"
#include "psx_cheats.h"
#include "psx_video.h"
#include "psx_ui_config.h"
#include "psx_glass.h"
#include "psx_typography.h"
#include "psx_audio.h"
#include "touch_gate.h"
#include "page.h"
#include "menu_hint.h"
#include "screen_size.h"
#include "dpad_motion.h"
#include "pad_mark.h"
#include "psx_joycon.h"
#include "psx_settings_tabs.h"
#include "psx_xmb.h"
#include "header_layout.h"
#include "page_repeat.h"
#include "exit_confirm.h"
#include <cmath>
#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <fcntl.h>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <zlib.h>
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_MAX_DIMENSIONS 1024
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
using std::string;
using std::vector;
namespace {
namespace jc=ns2ui::joycon;
static_assert(jc::clickL==HidNpadButton_StickL && jc::clickR==HidNpadButton_StickR &&
              jc::lsl==HidNpadButton_LeftSL && jc::lsr==HidNpadButton_LeftSR &&
              jc::rsl==HidNpadButton_RightSL && jc::rsr==HidNpadButton_RightSR &&
              jc::lsD==HidNpadButton_StickLDown && jc::rsD==HidNpadButton_StickRDown);
constexpr int W=1280,H=720;
const string home="sdmc:/switch/NS2xPCSX", saves=home+"/enhanced-saves", coverdir=home+"/covers", biosdir=home+"/bios", cacheDir=home+"/cache";
constexpr unsigned stateLimit=32*1024*1024;
static bool fileRead(const string& path,vector<uint8_t>& out,size_t limit) {
  out.clear();
  std::ifstream f(path,std::ios::binary|std::ios::ate); if(!f) return false;
  const auto n=f.tellg(); if(n<=0||static_cast<uint64_t>(n)>limit) return false;
  out.resize(static_cast<size_t>(n)); f.seekg(0);
  if(!f.read(reinterpret_cast<char*>(out.data()),n)){out.clear();return false;} return true;
}
static bool writeSafe(const string& path,const void* bytes,size_t size) {
  string tmp=path+".tmp"; FILE* f=fopen(tmp.c_str(),"wb"); if(!f)return false;
  bool ok=fwrite(bytes,1,size,f)==size && fflush(f)==0;
  if(fclose(f)!=0)ok=false;
  if(!ok||rename(tmp.c_str(),path.c_str())!=0){remove(tmp.c_str());return false;} return true;
}
static void mark(const char* stage,bool start=false) {
  if(FILE* f=fopen((home+"/launch.log").c_str(),start?"wb":"ab")){
    fprintf(f,"%s\n",stage); fflush(f); fclose(f);
  }
}
static string lower(string s) {for(auto& c:s)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s;}
static string stem(const string& s){const auto p=s.rfind('.');return p==string::npos?s:s.substr(0,p);}
static bool suffix(const string& s,const char* e){const auto n=strlen(e);return s.size()>n&&lower(s.substr(s.size()-n))==e;}
static string clean(string s){for(char& c:s)if(static_cast<unsigned char>(c)<32)c=' ';return s;}
struct Palette {uint32_t bg,panel,line,fg,dim,accent,sel; const char* name;};
constexpr Palette themes[]={
 {0x0c192b,0x152b43,0x46617c,0xe4f3ff,0xa7c2d9,0x42c7c9,0x244a65,"Midnight Ocean"},
 {0x07121e,0x101d30,0x456479,0xf2f8ff,0xaac6da,0x75f5e4,0x173b4b,"OLED Black"},
 {0x21162c,0x30213e,0x604e79,0xf4eaff,0xc0aacd,0xbc8df6,0x4c3766,"Classic Violet"},
 {0xede7dc,0xf8f3ea,0xa39aed,0x28213d,0x544860,0x6357a8,0xd9cff3,"Retro Ivory"},
 {0x0b0d12,0x151924,0x596987,0xeef1f7,0xb0bccf,0xff867b,0x2b3550,"Dark"},
 {0xe9edf3,0xffffff,0x8190a7,0x182233,0x4b576a,0x2459a6,0xd9e6fa,"Light"},
 {0x100c20,0x201637,0x655580,0xf2eaff,0xcbbedf,0x20d9ef,0x39235b,"Neon Cyber"},
 {0x0b1510,0x14271b,0x50724c,0xd7f0cb,0xb0cba9,0x89e070,0x254b30,"Retro CRT"},
 {0x090d20,0x141d3c,0x4d527e,0xf5f2ff,0xb6c1ed,0x51f6e1,0x233d67,"Vivid Arcade"}
};
struct Game {string name,path,id; bool nas=false;};
struct Cover {string name; vector<uint32_t> px; int w=0,h=0;};
struct App {
 Framebuffer fb{}; bool fbUp=false, fsUp=false, socketUp=false;
 ns2ui::UiPixels pixels{W,H}; int libraryResolution=0;
 bool resolutionRejected=false,waveMotion=true; u64 lastUiFrame=0;
 int settingsTab=0;
 std::array<uint32_t,80*45> ambient{}; int ambientTheme=-1;
 FT_Library ft=nullptr; FT_Face face=nullptr,wordmarkFace=nullptr; PadState pads[2]{};
 jc::Side side[2]{}; jc::Buttons controls[2]{};
 int menuPad=-1; u64 previousUi=0; bool heldPause=false,pauseEdge=false;
 uint32_t* buf=nullptr; unsigned stride=0;
 vector<Game> local,nas, shown; vector<Cover> art; std::set<string> favorites; vector<string> recent;
 string query,notice; u64 noteUntil=0, deadline=0, gameHintStarted=0; int selected=0,category=0,theme=1,menu=0; bool grid=true,quit=false,sound=true;
 enum class Mode { Library, Settings, Playing, Pause, Cheats }; Mode mode=Mode::Library;
 enum class Job { None, Scan, Load }; Job job=Job::None;
 Thread worker{}; std::atomic<bool> done{false}; bool success=false; ns2smb::Config cfg; Game queued{}, playing{};
 vector<string> names; string saveBase,remotePath,cachedId; ns2smb::CachedDisc cached; ns2smb::DiscStamp remoteStamp; bool reused=false; bool core=false; uint32_t cardCrc=0;
 vector<psxcheat::Entry> cheats;
 string cheatSerial;
 bool cheatsLoaded=false,cheatsUsed=false;
 int cheatCursor=0;
 static constexpr int cheatPage=7;
 std::atomic<uint64_t> transferAt{0},transferTotal{0}; std::atomic<bool> cancelTransfer{false};
 int frames=0; bool audioOn=false, attemptedAudio=false, audioPlaying=false;
 bool audioReported=false;
 // Every slot is aligned for audout; only audioBlock real frames are submitted.
 alignas(4096) std::array<std::array<int16_t,2048>,ns2ui::audioBuffers> audioMemory{};
 AudioOutBuffer audioBuffer[ns2ui::audioBuffers]{}; bool busy[ns2ui::audioBuffers]{};
 ns2ui::AudioStream audioStream;
 unsigned audioStarves=0,audioSubmitErrors=0;
 ns2ui::TouchGate touchGate; bool touchEnabled=true, pendingSearch=false; string pendingTouch;
 ns2ui::DpadMotion badgeMotion; ns2ui::PageRepeat pageRepeat; ns2ui::ExitConfirm exitConfirm; float badgeX=0,badgeY=0; u64 badgeTick=0;
 int screenSize=1;
 ns2ui::ScalePlan gameScale;
 ns2ui::Bilinear2xPlan bilinearScale;
 ns2ui::FpsCounter fpsDisplay;
 bool bilinear=false,showFps=false,enhanced=false;
 int topCrop=0;
 u64 fpsStart=0;unsigned fpsFrames=0;bool fpsLogged=false;
 static u64 now(){return armTicksToNs(armGetSystemTick());}
 const Palette& p() const{return themes[theme];}
 static uint32_t pixel(uint32_t c){return 0xff000000u|((c&255)<<16)|(c&0xff00)|((c>>16)&255);}
 void rect(int x,int y,int w,int h,uint32_t c) {
   int x2=pixels.x(std::min(W,x+w)),y2=pixels.y(std::min(H,y+h));
   x=pixels.x(std::max(0,x));y=pixels.y(std::max(0,y));
   if(x>=x2||y>=y2)return;
   for(int yy=y;yy<y2;++yy)std::fill(buf+yy*stride+x,buf+yy*stride+x2,pixel(c));
 }
 static uint32_t blend(uint32_t dst,uint32_t c,unsigned a){
   const unsigned r=((c>>16)*a+(dst&255)*(255-a))/255;
   const unsigned g=(((c>>8)&255)*a+((dst>>8)&255)*(255-a))/255;
   const unsigned b=((c&255)*a+((dst>>16)&255)*(255-a))/255;
   return 0xff000000u|r|(g<<8)|(b<<16);
 }
 void overlay(int x,int y,int w,int h,uint32_t c,unsigned opacity){
   if(!opacity)return;
   if(opacity>=255){rect(x,y,w,h,c);return;}
   int x2=pixels.x(std::min(W,x+w)),y2=pixels.y(std::min(H,y+h));
   for(int yy=pixels.y(std::max(0,y));yy<y2;++yy)for(int xx=pixels.x(std::max(0,x));xx<x2;++xx){
     auto& dst=buf[yy*stride+xx];dst=blend(dst,c,opacity);
   }
 }
 int text(int x,int y,int size,const string& s,uint32_t c,int maxw=1200,unsigned opacity=255,
          FT_Face custom=nullptr){
   FT_Face font=custom?custom:face;
   const int left=pixels.x(x),edge=pixels.x(x+maxw),baseline=pixels.y(y);
   const auto run=ns2ui::typeset(font,pixels.font(size),s,edge-left);
   for(size_t i=0;i<run.count;++i){
     const auto& entry=run.entries[i];
     if(FT_Load_Glyph(font,entry.glyph,ns2ui::fontFlags)||
        FT_Render_Glyph(font->glyph,FT_RENDER_MODE_NORMAL))continue;
     const auto* g=font->glyph;const auto& b=g->bitmap;
     const int sx=left+entry.x+g->bitmap_left,sy=baseline-g->bitmap_top;
     for(unsigned yy=0;yy<b.rows;++yy)for(unsigned xx=0;xx<b.width;++xx){
       const int ax=sx+xx,ay=sy+yy;
       if(ax<std::max(0,left)||ax>=std::min(pixels.w,edge)||ay<0||ay>=pixels.h)continue;
       const auto* row=b.pitch>=0?b.buffer+yy*b.pitch:b.buffer+(b.rows-1-yy)*(-b.pitch);
       const unsigned alpha=row[xx]*opacity/255;if(!alpha)continue;
       auto& dst=buf[ay*stride+ax];dst=blend(dst,c,alpha);
     }
   }
   return (left+run.width)*W/pixels.w;
 }
 void say(const string& msg){notice=msg;noteUntil=now()+4500000000ULL;}
 void scale(const uint32_t* data,int iw,int ih,int x,int y,int ow,int oh){
   if(!data||iw<=0||ih<=0||ow<=0||oh<=0||x<0||y<0||x+ow>W||y+oh>H)return;
   const int dw=pixels.x(x+ow)-pixels.x(x),dh=pixels.y(y+oh)-pixels.y(y);
   if(dw<=0||dh<=0)return;
   auto* dst=buf+pixels.y(y)*stride+pixels.x(x);
   int prior=-1;
   for(int yy=0;yy<dh;++yy,dst+=stride){
     const int sy=yy*ih/dh;
     if(sy==prior){std::copy_n(dst-stride,dw,dst);continue;}
     const auto* row=data+sy*iw;
     for(int xx=0;xx<dw;++xx)dst[xx]=row[xx*iw/dw];
     prior=sy;
   }
 }
 const Cover& cover(const Game& g) {
   auto found=std::find_if(art.begin(),art.end(),[&](const Cover& a){return a.name==g.name;});
   if(found!=art.end())return *found;
   if(art.size()>=16)art.erase(art.begin()); art.push_back(Cover{g.name,{},0,0}); auto& a=art.back();
   for(const auto* e:{".png",".jpg",".jpeg"}) {
     vector<uint8_t> d;
     if(!fileRead(coverdir+"/"+stem(g.name)+e,d,4*1024*1024))continue;
     int x=0,y=0,ch=0;
     if(!stbi_info_from_memory(d.data(),d.size(),&x,&y,&ch)||x<=0||y<=0||x>1024||y>1024)continue;
     auto* img=stbi_load_from_memory(d.data(),d.size(),&x,&y,&ch,4);
     if(!img)continue;
     a.w=x;a.h=y;a.px.resize(static_cast<size_t>(x)*y);
     memcpy(a.px.data(),img,a.px.size()*4);stbi_image_free(img);break;
   }
   return a;
 }
 void coverBox(const Game& g,int x,int y,int w,int h) {
   rect(x,y,w,h, p().bg);const auto& a=cover(g);
   if(a.px.empty()){rect(x+w/3,y+h/3,w/3,h/3,p().panel);text(x+w/3+5,y+h/2+6,15,"PCSX",p().dim);return;}
   int dw=w,dh=h; if(w*a.h>h*a.w)dw=h*a.w/a.h;else dh=w*a.h/a.w;
   scale(a.px.data(),a.w,a.h,x+(w-dw)/2,y+(h-dh)/2,dw,dh);
 }
 static uint32_t mix(uint32_t from,uint32_t to,unsigned a){
   const auto at=[&](unsigned shift){return ((((from>>shift)&255)*(255-a)+((to>>shift)&255)*a+127)/255)<<shift;};
   return at(16)|at(8)|at(0);
 }
 static bool pale(uint32_t color){
   return 54*((color>>16)&255)+183*((color>>8)&255)+19*(color&255)>128*256;
 }
 void rounded(int x,int y,int w,int h,int radius,uint32_t color,unsigned opacity=255){
   if(w<=0||h<=0||!opacity)return;
   radius=std::min({radius,w/2,h/2});
   if(radius<2){overlay(x,y,w,h,color,opacity);return;}
   // Rasterize the curve at the real framebuffer resolution. Blend just its
   // subpixel edges, while filling the interior with opaque horizontal runs.
   const int x0=pixels.x(x),x1=pixels.x(x+w),y0=pixels.y(y),y1=pixels.y(y+h);
   const int r=pixels.y(radius);
   for(int yy=std::max(0,y0);yy<std::min(pixels.h,y1);++yy){
     const float dy=std::max(0.f,r-0.5f-std::min(yy-y0,y1-1-yy));
     const float inset=dy>0?r-std::sqrt(std::max(0.f,r*float(r)-dy*dy)):0.f;
     const int n=static_cast<int>(inset);
     const int left=x0+n,right=x1-n-1;
     const unsigned edge=static_cast<unsigned>(opacity*(1.f-inset+n)+0.5f);
     if(left>right)continue;
     auto* row=buf+yy*stride;
     const int from=std::max(0,left+1),to=std::min(pixels.w,right);
     if(from<to){
       if(opacity==255)std::fill(row+from,row+to,pixel(color));
       else for(int xx=from;xx<to;++xx)row[xx]=blend(row[xx],color,opacity);
     }
     if(left>=0&&left<pixels.w)row[left]=blend(row[left],color,edge);
     if(right!=left&&right>=0&&right<pixels.w)row[right]=blend(row[right],color,edge);
   }
 }
 void glass(int x,int y,int w,int h,int radius,bool active=false,bool raised=false){
   const auto& c=p();const bool light=pale(c.panel);
   const uint32_t edge=active?mix(c.accent,c.fg,38):mix(c.line,c.fg,raised?83:42);
   const uint32_t body=active?mix(c.sel,c.accent,49):mix(c.panel,c.bg,raised?20:62);
   const uint32_t shine=mix(body,light?c.fg:0xb1e9ff,active?36:20);
   rounded(x,y+(raised?5:3),w,h,radius,light?0x22334b:0x020712,raised?85:55);
   rounded(x,y,w,h,radius,edge);
   rounded(x+1,y+1,w-2,h-2,radius-1,shine);
   rounded(x+2,y+4,w-4,h-6,radius-2,body);
   if(h>=65){
     const auto top=mix(body,light?c.fg:0xb1e9ff,active?33:24);
     const int gloss=std::min(22,h/5);
     for(int row=0;row<gloss;++row){
       const int inset=radius-std::min(row,radius/2);
       rect(x+inset,y+4+row,w-2*inset,1,mix(top,body,255*row/gloss));
     }
   }
 }
 void backdrop(){
   if(ambientTheme!=theme){
     const auto& c=p();const bool light=pale(c.panel);
     for(int y=0;y<45;++y)for(int x=0;x<80;++x){
       const double u=x/79.,v=y/44.;
       const auto glow=[](double x,double y){return std::max(0.0,1.0-x*x-y*y);};
       const auto t=glow((u-.17)*2.1,(v-.18)*2.6);
       const auto o=glow((u-.94)*2.8,(v-.42)*2.3);
       const auto a=mix(c.bg,light?0x62caba:0x155060,static_cast<unsigned>(t*t*(light?48:160)));
       const auto b=mix(a,light?0xaca4eb:0x48267b,static_cast<unsigned>(o*o*(light?38:123)));
       ambient[static_cast<size_t>(y)*80+x]=pixel(b);
     }
     ambientTheme=theme;
   }
   for(int gy=0;gy<45;++gy){
     const int y1=gy*pixels.h/45,y2=(gy+1)*pixels.h/45;
     auto* row=buf+y1*stride;
     for(int gx=0;gx<80;++gx)
       std::fill(row+gx*pixels.w/80,row+(gx+1)*pixels.w/80,ambient[static_cast<size_t>(gy)*80+gx]);
     for(int y=y1+1;y<y2;++y)std::copy_n(row,pixels.w,buf+y*stride);
   }
 }
 void drawWaves(){
   namespace wave=ns2ui::xmb;
   const auto& c=p();const bool light=pale(c.panel);
   const auto profile=wave::profile(now(),waveMotion);
   const float scale=float(pixels.h)/H;
   // Work only along four narrow ribbons, not across the whole framebuffer.
   // Core lines have physical-pixel coverage even in 1440p and 2160p mode.
   const auto blue=mix(c.accent,light?0x4470a8:0x86b9ff,117);
   const auto violet=mix(c.accent,light?0x6a4896:0xb89cfe,188);
   const auto teal=mix(c.accent,light?0x287a92:0x6affeb,114);
   const std::array<uint32_t,wave::layers> colors{violet,blue,teal,blue};
   constexpr unsigned strength[wave::layers]={57,72,93,61};
   for(int xx=0;xx<pixels.w;++xx){
     const float u=(xx+.5f)/pixels.w;
     for(int l=0;l<wave::layers;++l){
       const auto b=wave::sample(profile,l,u);
       const float center=b.center*scale, width=b.width*scale;
       const float lineWidth=(l==2?1.18f:.86f)*scale;
       const unsigned alpha=unsigned(strength[l]*b.weight*(light?.69f:1.f));
       const int y0=std::max(0,int(center-width)),y1=std::min(pixels.h,int(center+width)+1);
       for(int yy=y0;yy<y1;++yy){
         const float d=std::abs(yy+.5f-center);
         const float falloff=std::max(0.f,1.f-d/width);
         const float line=std::clamp(lineWidth+.5f-d,0.f,1.f);
         const auto a=unsigned(alpha*(.62f*falloff*falloff+.38f*line));
         if(a){auto& dst=buf[yy*stride+xx];dst=blend(dst,colors[l],a);}
       }
     }
   }
 }
 void strip(int x,int y,int w,int h,uint32_t left,uint32_t right){
   constexpr int segments=36;
   for(int i=0;i<segments;++i){
     int l=w*i/segments,r=w*(i+1)/segments;
     rect(x+l,y,r-l,h,mix(left,right,i*255/(segments-1)));
   }
 }
 u64 sampleControllers(bool consume=false){
   const auto before=menuPad;
   const auto oldSide=before>=0?side[before]:jc::Side::Disconnected;
   for(int i=0;i<2;++i){
     padUpdate(&pads[i]);
     const auto style=padGetStyleSet(&pads[i]);
     side[i]=!padIsConnected(&pads[i])?jc::Side::Disconnected:
       style==HidNpadStyleTag_NpadJoyLeft?jc::Side::Left:
       style==HidNpadStyleTag_NpadJoyRight?jc::Side::Right:jc::Side::Full;
     controls[i]=jc::map(side[i],padGetButtons(&pads[i]));
   }
   menuPad=jc::menuSlot(side[0],side[1]);
   const bool stable=!consume&&menuPad>=0&&menuPad==before&&side[menuPad]==oldSide;
   const u64 held=menuPad>=0?controls[menuPad].ui:0;
   const bool pause=menuPad>=0&&controls[menuPad].pause;
   const u64 pressed=stable?held&~previousUi:0;
   pauseEdge=stable&&pause&&!heldPause;
   previousUi=held;heldPause=pause;
   return pressed;
 }
 void pairControllers(){
   exitConfirm.reset();touchGate.suspend();pendingSearch=false;pendingTouch.clear();
   const Result hold=hidSetNpadJoyHoldType(HidNpadJoyHoldType_Horizontal);
   HidLaControllerSupportArg arg{};
   hidLaCreateControllerSupportArg(&arg);
   arg.hdr.player_count_min=2;arg.hdr.player_count_max=2;
   arg.hdr.enable_single_mode=0;arg.hdr.enable_permit_joy_dual=0;
   HidLaControllerSupportResultInfo info{};
   const Result rc=hidLaShowControllerSupport(&info,&arg);
   char line[120];
   std::snprintf(line,sizeof line,"two-player pairing: result 0x%x, hold 0x%x, players %d",
                 unsigned(rc),unsigned(hold),int(info.player_count));
   mark(line);
   sampleControllers(true);
   if(R_SUCCEEDED(rc)&&info.player_count>=2)say("Two controllers ready for local play");
   else say("Use HOME > Controllers > Change Grip/Order; press SL + SR on each.");
 }
 void sampleBadge(u64 held){
   const auto t=now();
   const double dt=badgeTick&&t>=badgeTick?(t-badgeTick)/1e9:1./60.;
   badgeTick=t;
   const auto stick=menuPad>=0?padGetStickPos(&pads[menuPad],0):HidAnalogStickState{};
   const bool single=menuPad>=0&&jc::sideways(side[menuPad]);
   const auto d=badgeMotion.step(held&HidNpadButton_Left,held&HidNpadButton_Right,held&HidNpadButton_Up,held&HidNpadButton_Down,
                                  single?0:stick.x/32767.0,single?0:stick.y/32767.0,dt);
   badgeX=d.x;badgeY=d.y;
 }
 void drawBadge(){
   namespace g=ns2ui::padmark;
   const int scale=pixels.w/W;
   const float dX=badgeX*1.6f,dY=badgeY*1.6f;
   const bool active=std::abs(badgeX)+std::abs(badgeY)>0.11f;
   for(int yy=0;yy<g::h*scale;++yy)for(int xx=0;xx<g::w*scale;++xx){
     const float x=(xx+.5f)/scale,y=(yy+.5f)/scale;
     auto& out=buf[(pixels.y(g::y)+yy)*stride+pixels.x(g::x)+xx];
     const auto paint=[&](float d,uint32_t color){
       const auto alpha=g::coverage(d,scale);
       if(alpha)out=alpha==255?pixel(color):blend(out,color,alpha);
     };
     const float shape=g::shell(x,y);
     paint(g::shell(x,y-1.6f)-.8f,0x101728);
     if(shape>1)continue;
     paint(shape,0x75849b);
     paint(shape+1.f,mix(0xf0f6ff,0xaabbd5,static_cast<unsigned>(std::clamp(y/43.f,0.f,1.f)*255)));
     // Separate directional buttons and inset analog sticks.
     const auto direction=[&](float bx,float by,float sx,float sy){
       paint(g::box(x,y,bx+dX,by+dY,sx,sy,.65f),active?0x075b63:0x273650);
     };
     direction(13,17,2,1.55f);direction(23,17,2,1.55f);
     direction(18,12,1.55f,2);direction(18,22,1.55f,2);
     for(const float knob:{28.5f,46.5f}){
       paint(g::circle(x,y,knob,27.5f,4.35f),0x52667c);
       paint(g::circle(x,y,knob+(knob<37?dX:0),27+(knob<37?dY:0),3.05f),0x202c42);
     }
     for(const float ctr:{33.f,42.f})paint(g::box(x,y,ctr,16.75f,1.9f,.85f,.55f),0x394b65);
     const auto face=[&](float bx,float by){paint(g::circle(x,y,bx,by,3.8f),0x243450);};
     face(57,11.5f);face(63.6f,18);face(57,24.5f);face(50.4f,18);
     // Triangle, circle, cross, square, in the classic PlayStation order.
     paint(std::min({g::capsule(x,y,57,9.3f,55.2f,12.7f,.48f),g::capsule(x,y,55.2f,12.7f,58.8f,12.7f,.48f),g::capsule(x,y,58.8f,12.7f,57,9.3f,.48f)}),0x72efd4);
     paint(std::abs(g::circle(x,y,63.6f,18,1.72f))-.56f,0xff8995);
     paint(std::min(g::capsule(x,y,55.65f,23.15f,58.35f,25.85f,.55f),g::capsule(x,y,58.35f,23.15f,55.65f,25.85f,.55f)),0x91cfff);
     paint(std::abs(g::box(x,y,50.4f,18,1.65f,1.65f,.14f))-.48f,0xf5abed);
   }
 }
 void key(int x,int y,int w,const string& glyph,bool primary=false,unsigned a=255){
   const auto k=primary?0x75ffe0u:(pale(p().panel)?0x303d69u:0xb6c7f5u);
   rounded(x,y,w,31,8,k,a);
   FT_Face strong=wordmarkFace?wordmarkFace:face;
   const int budget=w-6;
   const auto label=ns2ui::typeset(strong,pixels.font(17),glyph,pixels.x(budget));
   const int labelWidth=(label.width*W+pixels.w-1)/pixels.w;
   const int inset=std::max(3,(w-labelWidth)/2);
   text(x+inset,y+22,17,glyph,pale(k)?0x071429:0xffffff,w-inset-3,a,strong);
 }
 void centeredLabel(int x,int y,int w,int size,const string& label,uint32_t color){
   FT_Face strong=wordmarkFace?wordmarkFace:face;
   const auto run=ns2ui::typeset(strong,pixels.font(size),label,pixels.x(w-14));
   const int logical=(run.width*W+pixels.w-1)/pixels.w;
   const int inset=std::max(7,(w-logical)/2);
   text(x+inset,y,size,label,color,w-inset-7,255,strong);
 }
 void navTile(int x,int y,int w,int h,bool active=false){
   const auto& c=p();const bool light=pale(c.panel);
   const auto edge=active?mix(c.accent,c.fg,42):mix(c.line,c.fg,70);
   const auto fill=active?mix(c.sel,c.accent,light?42:36):mix(c.panel,c.bg,18);
   rounded(x,y,w,h,10,edge);
   rounded(x+1,y+1,w-2,h-2,9,fill);
 }
 void binding(int x,int y,int keyW,const string& button,const string& caption,int maxw,bool primary=false){
   glass(x-6,y-5,maxw,41,15,primary);
   key(x,y,keyW,button,primary);
   text(x+keyW+9,y+22,21,caption,p().fg,maxw-keyW-18);
 }
 int pageSize() const{return grid?12:10;}
 void drawLibrary(){
   const auto& c=p();backdrop();drawWaves();
   const bool light=pale(c.panel);
   const uint32_t sea=light?0x005f7b:0x5fffe9, orchid=light?0x71319f:0xc989ff;
   glass(22,9,1236,111,18,false,true);
   drawBadge();
   FT_Face brand=wordmarkFace?wordmarkFace:face;
   const int split=text(117,53,37,"NS2x",c.fg,108,255,brand);
   const int brandEnd=text(split+2,53,37,"PCSX",sea,117,255,brand);
   strip(117,61,std::max(1,brandEnd-117),2,orchid,sea);
   navTile(332,24,118,33);
   centeredLabel(332,46,118,16,"ENHANCED",c.fg);
   const char* tabs[]={"ALL GAMES","FAVOURITES","RECENT","NAS"};
   key(ns2ui::Zl.x,76,ns2ui::Zl.w,"ZL");
   for(int i=0;i<4;i++){
     const auto t=ns2ui::category(i);
     navTile(t.x,74,t.w,35,i==category);
     if(i==category)rect(t.x+14,104,t.w-28,2,sea);
     centeredLabel(t.x,98,t.w,18,tabs[i],c.fg);
   }
   key(ns2ui::Zr.x,76,ns2ui::Zr.w,"ZR");
   const auto search=ns2ui::SearchBar;
   navTile(search.x,ns2ui::searchTop,search.w,ns2ui::searchHeight);
   text(search.x+18,49,22,query.empty()?"Search your library":clean(query),c.fg,search.w-141,255,wordmarkFace);
   if(touchEnabled)text(search.end()-117,48,16,"Tap to search",c.dim,104);
   const int start=ns2ui::pageStart(selected,pageSize(),shown.size()),end=std::min(start+pageSize(),static_cast<int>(shown.size()));
   const int pages=std::max(1,(static_cast<int>(shown.size())+pageSize()-1)/pageSize());
   const auto pg=ns2ui::topRightCell(0),total=ns2ui::topRightCell(1),view=ns2ui::topRightCell(2);
   for(auto cell:{view,pg,total})navTile(cell.x,74,cell.w,35);
   key(view.x+6,76,29,"+");
   text(view.x+45,98,18,grid?"Grid view":"List view",c.fg,view.w-49);
   centeredLabel(pg.x,98,pg.w,17,"Page "+std::to_string(start/pageSize()+1)+" / "+std::to_string(pages),c.fg);
   centeredLabel(total.x,98,total.w,17,std::to_string(shown.size())+" games",c.fg);
   if(shown.empty()){
     glass(34,139,1209,214,24,false,true);
     text(61,185,17,"PLAYSTATION LIBRARY",c.accent);
     text(61,238,32,job!=Job::None?"Contacting your NAS...":"No PlayStation games in this view",c.fg);
     text(61,279,20,job!=Job::None?"The game library will refresh when the scan finishes.":"Try another category or refresh your library.",c.dim);
   }
   if(grid)for(int i=start;i<end;++i){
     int n=i-start,x=34+n%4*306,y=139+n/4*174;
     glass(x,y,291,163,17,i==selected,i==selected);
     coverBox(shown[i],x+95,y+9,101,120);
     text(x+12,y+151,18,clean(stem(shown[i].name)),c.fg,264,255,i==selected?wordmarkFace:face);
     if(shown[i].nas)text(x+236,y+28,13,"NAS",c.accent);
   } else if(!shown.empty()){
     for(int i=start;i<end;++i){const int y=141+(i-start)*50;
       const bool focus=i==selected;
       glass(35,y,802,45,13,focus);
       text(54,y+30,22,clean(stem(shown[i].name)),c.fg,682,255,focus?wordmarkFace:face);
       rounded(744,y+10,67,25,8,focus?mix(c.panel,c.accent,39):c.panel);
       text(757,y+28,15,shown[i].nas?"NAS":"SD",c.fg);
     }
     // Position indicator only: keep touch gestures on the tested page path.
     rounded(842,141,10,492,5,c.line);
     const auto bar=ns2ui::scrollbar(start/pageSize(),pages,492);
     rounded(842,141+bar.offset,10,bar.size,5,c.accent);
     glass(858,141,384,491,24,false,true);coverBox(shown[selected],930,165,240,340);
     text(877,546,20,clean(stem(shown[selected].name)),c.fg,345);
     text(877,587,16,shown[selected].nas?"Network library":"SD card library",c.dim,345);
   }
   glass(22,663,1236,55,18,false,true);
   binding(35,678,34,"A","Play",135,true);
   binding(178,678,34,"Y","Settings",167);
   binding(352,678,34,"X","Refresh",166);
   binding(525,678,48,"RS","Favourite",211);
   rect(754,677,2,34,c.line);
   binding(783,678,53,"L/R","Page / Hold",222);
   binding(ns2ui::exitButtonX,678,34,"B","Exit",140);
   if(job==Job::Load){
     const auto at=transferAt.load(std::memory_order_relaxed),totalBytes=transferTotal.load(std::memory_order_relaxed);
     glass(230,583,820,70,17,true,true);
     const string progress=totalBytes?std::to_string(static_cast<unsigned>(at*100/totalBytes))+"%":string("connecting");
     text(250,612,21,"Caching disc to SD: "+progress,c.fg,700);
     text(250,640,17,"B cancels. The NAS copy stays untouched.",c.dim,700);
   }
   if(mode==Mode::Library&&now()<noteUntil){
     glass(32,603,608,49,15,false,true);
     text(49,634,20,notice,c.fg,572);
   }
   if(mode==Mode::Library&&exitConfirm.pending(now())){
     const auto box=ns2ui::exitPrompt;
     glass(box.x,ns2ui::exitPromptTop,box.w,ns2ui::exitPromptHeight,14,true,true);
     text(box.x+15,ns2ui::exitPromptTop+28,21,"Press B again to exit",c.fg,box.w-30);
     rect(ns2ui::exitButtonX+16,ns2ui::exitPromptTop+ns2ui::exitPromptHeight,3,7,c.accent);
   }
 }
 static const char* settingLabel(ns2ui::Setting row){
   using S=ns2ui::Setting;
   switch(row){
     case S::Theme:return "Theme";case S::WaveMotion:return "XMB wave motion";
     case S::Resolution:return "Docked library resolution";case S::Screen:return "Game screen size";
     case S::Fps:return "FPS counter";case S::Audio:return "Game audio";
     case S::Filter:return "Game filter";case S::ThreeD:return "3D resolution";
     case S::Touch:return "Touch controls";case S::Pair:return "Pair two Joy-Con";
     case S::RefreshNas:return "Refresh NAS library";case S::RescanCovers:return "Rescan cover art";
     default:return "";
   }
 }
 const char* settingValue(ns2ui::Setting row) const {
   using S=ns2ui::Setting;
   static const char* resolutionLabels[]={"Standard (720p)","1440p docked","4K docked"};
   switch(row){
     case S::Theme:return p().name;case S::WaveMotion:return waveMotion?"Animated":"Still";
     case S::Resolution:return resolutionLabels[libraryResolution];case S::Screen:return ns2ui::screenNames[screenSize];
     case S::Fps:return showFps?"On":"Off";case S::Audio:return sound?"On":"Off";
     case S::Filter:return bilinear?"2x Bilinear":"Nearest";case S::ThreeD:return enhanced?"2x Enhanced":"Native";
     case S::Touch:return touchEnabled?"On":"Off";case S::Pair:return "Open pairing";
     case S::RefreshNas:return "Refresh";case S::RescanCovers:return "Rescan";
     default:return "";
   }
 }
 void drawMenu(bool paused){
   const auto& c=p();overlay(0,0,W,H,0x030610,165);
   glass(218,76,844,571,26,false,true);
   text(259,131,34,paused?"Game paused":"Settings",c.fg,750,255,wordmarkFace);
   const bool hasNotice=now()<noteUntil;
   if(!paused){
     const auto& tab=ns2ui::settingsTabs[settingsTab];
     text(260,157,18,hasNotice?notice:tab.description,hasNotice?c.accent:c.dim,734);
     key(260,179,35,"L");key(985,179,35,"R");
     for(int i=0;i<int(ns2ui::settingsTabs.size());++i){
       const int x=307+i*170;
       navTile(x,177,158,35,settingsTab==i);
       if(settingsTab==i)rect(x+15,207,128,2,c.accent);
       centeredLabel(x,201,158,19,ns2ui::settingsTabs[i].title,c.fg);
     }
     for(int i=0;i<tab.count;++i){
       const int y=239+i*54;const auto row=tab.rows[i];
       navTile(260,y,760,43,menu==i);
       text(282,y+29,22,settingLabel(row),c.fg,457,255,menu==i?wordmarkFace:face);
       text(757,y+29,20,settingValue(row),c.fg,245,255,wordmarkFace);
     }
   }else{
     text(260,157,18,clean(stem(playing.name)),c.dim,734);
     const char* labels[]={"Resume game","Game screen size","Top crop","Save state","Load state","Cheats","Reset game","Return to library"};
     const char* values[]={"",ns2ui::screenNames[screenSize],ns2ui::topCropNames[topCrop],"","","","",""};
     text(260,188,16,"PLAY & SAVE",c.accent);
     text(260,387,16,"GAME SESSION",c.accent);
     for(int i=0;i<8;++i){
       const int y=199+i*33+(i>=5?31:0);
       navTile(260,y,760,30,menu==i);
       if(menu==i)rounded(265,y+6,3,18,1,c.accent);
       text(280,y+22,21,labels[i],c.fg,440,255,menu==i?wordmarkFace:face);
       if(*values[i])text(762,y+22,19,values[i],c.fg,246);
     }
     if(hasNotice)text(262,557,18,notice,c.accent,718);
   }
   rect(260,569,760,1,c.line);
   binding(260,587,33,"A","Select",166,true);
   binding(450,587,66,"<  >","Change value",286);
   binding(866,587,33,"B",paused?"Resume":"Back",155);
 }
 void drawCheats(){
   const auto& c=p();overlay(0,0,W,H,0x030610,165);
   glass(212,63,856,594,26,false,true);
   text(260,124,34,"In-game cheats",c.fg,750,255,wordmarkFace);
   const string title=clean(stem(playing.name))+(cheatSerial.empty()?"":"  |  "+cheatSerial);
   text(260,155,18,title,c.dim,760);
   if(cheats.empty()){
     text(280,235,26,"No built-in cheats for this disc",c.fg,715);
     text(280,270,18,"Codes are matched to the disc ID, not the filename.",c.dim,715);
   }else{
     const int base=cheatCursor/cheatPage*cheatPage;
     for(int i=base;i<std::min(base+cheatPage,static_cast<int>(cheats.size()));++i){
       const int y=180+(i-base)*48;
       const auto& entry=cheats[i];
       glass(260,y,760,42,14,i==cheatCursor);
       if(i==cheatCursor)rounded(265,y+6,4,30,2,c.accent);
       text(282,y+28,21,entry.label,c.fg,590);
       rounded(925,y+7,80,28,8,entry.active?mix(c.accent,c.panel,125):c.bg);
       text(946,y+27,17,entry.active?"ON":"OFF",entry.active?c.fg:c.dim,54);
     }
     text(262,534,16,std::to_string(cheatCursor+1)+" / "+std::to_string(cheats.size()),c.dim,190);
   }
   if(!cheats.empty()){
     text(262,566,17,cheatsUsed?"Saving is paused until you relaunch the game.":
          "Enabling a code pauses card and save-state writes for this play session.",c.accent,760);
   }
   if(now()<noteUntil)text(262,590,16,notice,c.dim,760);
   rect(260,604,760,1,c.line);
   if(!cheats.empty()){
     binding(260,615,33,"A","Toggle",165,true);
     binding(456,615,55,"L/R","Page",165);
   }
   binding(866,615,33,"B","Back",155);
 }
 void openCheats(){
   if(!cheatsLoaded){
     cheatSerial=psx::discSerial();
     cheats=psxcheat::load("romfs:/psx-cheats.tsv",cheatSerial);
     cheatsLoaded=true;cheatCursor=0;
   }
   noteUntil=0;mode=Mode::Cheats;
 }
 void toggleCheat(){
   auto& entry=cheats[cheatCursor];
   if(!entry.active){
     unsigned active=0;
     for(const auto& other:cheats){
       if(!other.active)continue;
       ++active;
       if(psxcheat::overlaps(entry,other)){say("Turn off the overlapping cheat first.");return;}
     }
     if(active>=psxcheat::maxActive){say("Up to 8 codes at once.");return;}
     if(!cheatsUsed){
       battery(); // Preserve normal progress made before enabling cheats.
       auto* card=psx::memoryCard();const auto size=psx::memoryCardSize();
       if(card&&size&&size<=1024*1024&&crc32(0,card,size)!=cardCrc){
         say("Could not save your card. No cheat was enabled.");return;
       }
       cheatsUsed=true;
     }
   }
   std::vector<std::string> active;
   for(const auto& cheat:cheats)
     if(&cheat==&entry?!entry.active:cheat.active)active.push_back(cheat.code);
   psx::applyCheats(active);
   entry.active=!entry.active;
   say(entry.active?"Code enabled":"Code off. Previous effects may last until restart.");
 }
 void drawFps(){
   if(!showFps)return;
   const auto& c=p();
   char label[32];
   if(fpsDisplay.fps()>0)snprintf(label,sizeof label,"FPS %.1f / %.1f",fpsDisplay.fps(),psx::fps());
   else snprintf(label,sizeof label,"FPS ... / %.1f",psx::fps());
   glass(1058,16,206,35,11,false,true);
   text(1071,40,19,label,c.fg,183);
 }
 void drawLaunchHint(){
   const unsigned a=ns2ui::hintOpacity(gameHintStarted,now());
   if(!a)return;
   rounded(380,43,520,62,16,0x0a1422,a*228/255);
   rounded(397,47,486,3,1,0x91e2e8,a);
   const bool single=menuPad>=0&&jc::sideways(side[menuPad]);
   const int keyWidth=single?174:108;
   key(400,59,keyWidth,single?"SL + SR + Stick":"L + R + +",true,a);
   text(415+keyWidth,84,24,"Open in-game menu",0xffffff,460-keyWidth,a);
 }
 void scanDir(const string& dir,int depth) {
   if(depth>4||local.size()>=2048)return;
   DIR* d=opendir(dir.c_str());if(!d)return;
   while(local.size()<2048){
     auto* ent=readdir(d);if(!ent)break;
     string n=ent->d_name;if(n.empty()||n[0]=='.'||n.find('/')!=string::npos)continue;
     auto path=dir+"/"+n;struct stat st{}; if(lstat(path.c_str(),&st)!=0)continue;
     if(S_ISDIR(st.st_mode))scanDir(path,depth+1);
     else if(S_ISREG(st.st_mode)&&(suffix(n,".cue")||suffix(n,".chd")||suffix(n,".pbp")||suffix(n,".iso")))local.push_back({n,path,"sd:"+path,false});
   }
   closedir(d);
 }
 void rebuild(){
   shown.clear();auto needle=lower(query);
   auto add=[&](const Game& g){
     if(!needle.empty()&&lower(g.name).find(needle)==string::npos)return;
     if(category==1&&!favorites.count(g.id))return;
     if(category==2&&std::find(recent.begin(),recent.end(),g.id)==recent.end())return;
     if(category==3&&!g.nas)return;
     shown.push_back(g);
   };
   for(const auto& g:local)add(g);for(const auto& g:nas)add(g);
   if(category==2)std::stable_sort(shown.begin(),shown.end(),[&](const Game& a,const Game& b){return std::find(recent.begin(),recent.end(),a.id)<std::find(recent.begin(),recent.end(),b.id);});
   else std::stable_sort(shown.begin(),shown.end(),[](const Game& a,const Game& b){return lower(a.name)<lower(b.name);});
   selected=ns2ui::move(selected,0,shown.size());
 }
 void scan(){local.clear();scanDir("sdmc:/roms/ps1",0);art.clear();rebuild();}
 bool socketLocal(){
   if(socketUp)return true;
   auto cfgSocket=*socketGetDefaultInitConfig(); cfgSocket.bsd_service_type=BsdServiceType_Auto;
   socketUp=R_SUCCEEDED(socketInitialize(&cfgSocket)); return socketUp;
 }
 static void runWorker(void* data){
   auto& a=*static_cast<App*>(data);
   try { a.success=a.job==Job::Scan?ns2smb::games(a.cfg,a.names):
       ns2smb::download_game(a.cfg,a.queued.name,a.remotePath,&a.transferAt,&a.transferTotal,&a.cancelTransfer,
         a.cachedId==a.queued.id?&a.cached:nullptr,&a.remoteStamp,&a.reused); }
   catch(...){a.success=false;}
   a.done.store(true,std::memory_order_release);
 }
 bool startJob(Job j){
   if(job!=Job::None||!socketLocal())return false;
   done.store(false,std::memory_order_relaxed);job=j;
   if(R_FAILED(threadCreate(&worker,runWorker,this,nullptr,128*1024,0x32,-2))){job=Job::None;return false;}
   if(R_FAILED(threadStart(&worker))){threadClose(&worker);job=Job::None;return false;}
   return true;
 }
 void refreshNas(){
   if(job!=Job::None){say("A NAS request is already running");return;}
   vector<uint8_t> b;ns2smb::Config next;
   if(!fileRead(home+"/smb.conf",b,4096)||!ns2smb::parse(string(b.begin(),b.end()),next)){say("Check smb.conf on your SD card");return;}
   dropCache();cfg=std::move(next);nas.clear();rebuild();
   say(startJob(Job::Scan)?"Connecting to your NAS...":"Could not start NAS networking");
 }
 void poll(){
   if(job==Job::None||!done.load(std::memory_order_acquire))return;
   threadWaitForExit(&worker);threadClose(&worker);
   auto op=job;job=Job::None;
   if(op==Job::Scan){
     if(success)for(const auto& n:names)nas.push_back({n,n,"nas:"+cfg.host+"/"+cfg.share+"/"+cfg.folder+"/"+n,true});
     rebuild();say(success?"NAS library refreshed":"NAS connection failed");
   } else if(success && !cancelTransfer.load() && mode==Mode::Library){
     if(reused){remotePath=cached.path;mark("SMB: reused verified SD copy");}
     else {dropCache();cached={remotePath,remoteStamp};cachedId=queued.id;mark("SMB: completed new SD copy");}
     openGame(queued,remotePath);
     if(!core)dropCache();
   } else {
     if(!remotePath.empty())remove(remotePath.c_str());
     remotePath.clear();mark("SMB transfer not completed");
     say(cancelTransfer.load()?"Copy cancelled":"Could not cache the NAS disc");
   }
 }
 static bool accessible(const string& path) {
   struct stat st{}; return stat(path.c_str(),&st)==0&&S_ISREG(st.st_mode)&&st.st_size>0;
 }
 static bool validCue(const string& path) {
   vector<uint8_t> bytes;if(!fileRead(path,bytes,65536))return false;
   const string dir=path.substr(0,path.rfind('/'));std::istringstream input(string(bytes.begin(),bytes.end()));
   bool good=false;string line;
   while(std::getline(input,line)){
     size_t at=line.find_first_not_of(" 	");
     if(at==string::npos||line.size()<at+5||lower(line.substr(at,4))!="file"||(line[at+4]!=' '&&line[at+4]!=char(9)))continue;
     at=line.find_first_not_of(" 	",at+4);if(at==string::npos)return false;
     const bool quoted=line[at]=='"';if(quoted)++at;
     const auto end=quoted?line.find(char(34),at):line.find_first_of(" \t\r",at);
     if(end==string::npos)return false;
     const auto n=line.substr(at,end-at);
     if(n.empty()||n[0]=='.'||n.find('/')!=string::npos||n.find(char(92))!=string::npos||
        n.find(':')!=string::npos||std::any_of(n.begin(),n.end(),[](unsigned char c){return c<32||c==127;})||
        !accessible(dir+"/"+n))return false;
     good=true;
   }
   return good;
 }
 void choose(bool fromTouch=false){
   if(shown.empty()||job!=Job::None)return;
   Game g=shown[selected]; mark(g.nas?"launch: SMB":"launch: SD",true);
   mark(fromTouch?"input: touch release":"input: controller");
   touchGate.suspend();pendingTouch.clear();
   if(g.nas){
     if(!hasBios()){say("Add your PS1 BIOS to the app's bios folder");mark("BIOS file missing");return;}
     if(cachedId!=g.id)dropCache();
     queued=g;transferAt=0;transferTotal=0;cancelTransfer=false;reused=false;remoteStamp={};
     remotePath=cacheDir+"/disc-"+std::to_string(now())+(suffix(g.name,".chd")?".chd":".pbp");
     if(!startJob(Job::Load)){remotePath.clear();say("Could not start NAS networking");}
     return;
   }
   openGame(g,g.path);
 }
 bool hasBios()const{
   for(const auto* n:{"scph5500.bin","scph5501.bin","scph5502.bin","scph1001.bin","scph7502.bin","PSXONPSP660.bin"}){
     struct stat st{};
     if(stat((biosdir+"/"+n).c_str(),&st)==0&&S_ISREG(st.st_mode)&&st.st_size==524288)return true;
   }
   return false;
 }
 void openGame(const Game& g,const string& path){
   if(!accessible(path)||(suffix(path,".cue")&&!validCue(path))){say("Disc or referenced BIN not found. Check the CUE.");cleanCache();return;}
   if(!hasBios()){say("Add your PS1 BIOS to the app's bios folder");mark("BIOS file missing");cleanCache();return;}
   string err;
   try{
     if(!psx::open(path,biosdir,saves,err,enhanced)){mark("core load rejected disc");say(err);cleanCache();return;}
     core=true;playing=g;cheats.clear();cheatSerial.clear();cheatsLoaded=cheatsUsed=false;
     mark(enhanced?"core loaded: 2x enhanced 3D requested":"core loaded: native 3D");
     const auto hash=crc32(0,reinterpret_cast<const uint8_t*>(g.id.data()),g.id.size());
     char id[16];snprintf(id,sizeof id,"%08lx",static_cast<unsigned long>(hash));
     saveBase=saves+"/"+string(id)+(g.nas?".nas":".sd");
     auto* card=psx::memoryCard();const size_t n=psx::memoryCardSize(); vector<uint8_t> data;
     if(card&&n&&n<=1024*1024&&fileRead(saveBase+".mcr",data,1024*1024)&&data.size()==n)memcpy(card,data.data(),n);
     cardCrc=card&&n?crc32(0,card,n):0;
     frames=0;gameHintStarted=0;attemptedAudio=false;fpsDisplay.reset();fpsStart=0;fpsFrames=0;fpsLogged=false;deadline=now();mode=Mode::Playing;mark("disc loaded");
     recent.erase(std::remove(recent.begin(),recent.end(),g.id),recent.end());recent.insert(recent.begin(),g.id);
     if(recent.size()>64)recent.resize(64);
   }catch(...){mark("core initialization threw");psx::close();core=false;mode=Mode::Library;say("The game could not start");cleanCache();}
 }
 void cleanCache(){
   if(!remotePath.empty()&&remotePath!=cached.path)remove(remotePath.c_str());
   remotePath.clear();
 }
 void dropCache(){
   if(!cached.path.empty())remove(cached.path.c_str());
   cached={};cachedId.clear();
 }
 void audioStart() {
   attemptedAudio=true;if(!sound)return;mark("initializing audio");
   if(R_FAILED(audoutInitialize())){mark("audio unavailable");return;}
   const auto output=audoutGetSampleRate();
   if(audoutGetChannelCount()!=2||audoutGetPcmFormat()!=PcmFormat_Int16||
      !audioStream.start(static_cast<uint32_t>(psx::rate()),output)){
     audoutExit();mark("unsupported audio output format");return;
   }
   audioOn=true;audioPlaying=false;audioReported=false;
   audioStarves=audioSubmitErrors=0;std::fill(std::begin(busy),std::end(busy),false);
 }
 void audioStats(){
   char line[132];
   snprintf(line,sizeof line,"audio: queue-empty polls=%u, FIFO overflow frames=%llu, submit errors=%u",
            audioStarves,static_cast<unsigned long long>(audioStream.overflow()),audioSubmitErrors);
   mark(line);
   audioReported=true;
 }
 void audioStop(){
   if(!audioOn)return;
   if(audioPlaying)audoutStopAudioOut();
   bool flushed=false;audoutFlushAudioOutBuffers(&flushed);
   audoutExit();audioOn=false;audioPlaying=false;
   if(!audioReported||audioStarves||audioSubmitErrors||audioStream.overflow())audioStats();
 }
 bool startAudioOutput(){
   if(R_SUCCEEDED(audoutStartAudioOut())){audioPlaying=true;mark("audio started");return true;}
   mark("audio start failed");audioStop();return false;
 }
 void audioPush(){
   if(!audioOn)return;
   // The release call writes one pointer, not a dereferenceable list of
   // untrusted buffers. Drain at most the number of submitted local slots.
   for(size_t j=0;j<ns2ui::audioBuffers;++j){
     AudioOutBuffer* released=nullptr;u32 count=0;
     if(R_FAILED(audoutGetReleasedAudioOutBuffer(&released,&count))||!count||!released)break;
     for(size_t i=0;i<ns2ui::audioBuffers;++i)if(released==&audioBuffer[i])busy[i]=false;
   }
   size_t queued=std::count(std::begin(busy),std::end(busy),true);
   if(audioPlaying&&queued==0)++audioStarves;
   const auto& input=psx::audio();
   audioStream.add(input.data(),input.size()/2);
   for(size_t i=0;i<ns2ui::audioBuffers&&audioStream.pending()>=ns2ui::audioBlock;++i){
     if(busy[i])continue;
     auto& out=audioMemory[i];audioStream.peek(out.data(),ns2ui::audioBlock);
     auto& b=audioBuffer[i];b={};b.buffer=out.data();b.buffer_size=sizeof(out);b.data_size=ns2ui::audioBlock*4;
     auto rc=audoutAppendAudioOutBuffer(&b);
     // Some service implementations only accept buffers after Start.
     if(R_FAILED(rc)&&!audioPlaying&&queued==0){
       if(!startAudioOutput())return;
       rc=audoutAppendAudioOutBuffer(&b);
     }
     if(R_FAILED(rc)){++audioSubmitErrors;break;}
     audioStream.consume(ns2ui::audioBlock);busy[i]=true;++queued;
   }
   if(!audioPlaying&&queued>=ns2ui::audioPrime)startAudioOutput();
 }
 void battery(){
   auto* card=psx::memoryCard();const size_t n=psx::memoryCardSize();
   if(!core||cheatsUsed||!card||!n||n>1024*1024)return;
   const auto hash=crc32(0,card,n);
   if(hash!=cardCrc){
     if(writeSafe(saveBase+".mcr",card,n))cardCrc=hash;
     else mark("memory card write failed");
   }
 }
 void stopGame(){
   if(core){battery();audioStop();psx::close();core=false;mark("returned from game");}
   cleanCache();mode=Mode::Library;rebuild();
 }
 bool state(bool save){
   if(!core||cheatsUsed)return false;
   vector<uint8_t> data;
   if(save)return psx::saveState(data)&&writeSafe(saveBase+".state",data.data(),data.size());
   return fileRead(saveBase+".state",data,stateLimit)&&psx::loadState(data);
 }
 static psx::Pad controller(u64 h){
   psx::Pad out;
   const auto button=[&](u64 key,unsigned id){if(h&key)out.digital|=1u<<id;};
   button(HidNpadButton_B,RETRO_DEVICE_ID_JOYPAD_B);button(HidNpadButton_A,RETRO_DEVICE_ID_JOYPAD_A);
   button(HidNpadButton_X,RETRO_DEVICE_ID_JOYPAD_X);button(HidNpadButton_Y,RETRO_DEVICE_ID_JOYPAD_Y);
   button(HidNpadButton_Minus,RETRO_DEVICE_ID_JOYPAD_SELECT);button(HidNpadButton_Plus,RETRO_DEVICE_ID_JOYPAD_START);
   button(HidNpadButton_Up|HidNpadButton_StickLUp,RETRO_DEVICE_ID_JOYPAD_UP);
   button(HidNpadButton_Down|HidNpadButton_StickLDown,RETRO_DEVICE_ID_JOYPAD_DOWN);
   button(HidNpadButton_Left|HidNpadButton_StickLLeft,RETRO_DEVICE_ID_JOYPAD_LEFT);
   button(HidNpadButton_Right|HidNpadButton_StickLRight,RETRO_DEVICE_ID_JOYPAD_RIGHT);
   button(HidNpadButton_L,RETRO_DEVICE_ID_JOYPAD_L);button(HidNpadButton_R,RETRO_DEVICE_ID_JOYPAD_R);
   button(HidNpadButton_ZL,RETRO_DEVICE_ID_JOYPAD_L2);button(HidNpadButton_ZR,RETRO_DEVICE_ID_JOYPAD_R2);
   return out;
 }
 void frame(){
   const u64 period=static_cast<u64>(1000000000.0/psx::fps());
   const u64 t=now();
   if(t<deadline)return;
   if(t-deadline>period*3)deadline=t;
   const auto p1=controller(controls[0].game),p2=controller(controls[1].game);
   // A brief display stall need not permanently lose an emulation frame.
   // Cap catch-up work to two frames and retain the original game clock.
   for(int step=0;step<2&&t>=deadline;++step){
     deadline+=period;
     if(frames==0)mark("entering first emulation frame");
     try{psx::tick(p1,p2);}catch(...){mark("core frame failed");stopGame();say("The game stopped. See launch.log.");return;}
     ++frames;if(frames==1){gameHintStarted=now();mark("first emulation frame returned");}
     if(!attemptedAudio&&frames==8)audioStart();
     if(showFps)fpsDisplay.frame(now());
     audioPush(); if(frames==60)mark("60 emulation frames returned");
     if(frames%300==0)battery();
     if(!fpsLogged&&frames>=60){
       if(!fpsStart)fpsStart=t;
       else if(t-fpsStart>=5000000000ULL){
         char info[112];snprintf(info,sizeof info,"emulation: %.1f FPS measured / %.1f FPS target (5 sec)",
                                fpsFrames*1000000000.0/(t-fpsStart),psx::fps());
         mark(info);fpsLogged=true;if(audioOn)audioStats();
       }
       ++fpsFrames;
     }
   }
 }
 void input(u64 press,u64 held){
   constexpr u64 shoulder=HidNpadButton_L|HidNpadButton_R;
   if(mode!=Mode::Library){pageRepeat.suspend((held&shoulder)!=0);exitConfirm.reset();}
   if(mode==Mode::Playing){
     if(pauseEdge){mode=Mode::Pause;gameHintStarted=0;menu=0;fpsDisplay.reset();fpsStart=0;fpsFrames=0;audioStop();return;}
     frame();return;
   }
   if(mode==Mode::Cheats){
     if(press&HidNpadButton_B){mode=Mode::Pause;noteUntil=0;return;}
     if(cheats.empty())return;
     const int count=static_cast<int>(cheats.size());
     if(press&HidNpadButton_L)cheatCursor=std::max(0,cheatCursor-cheatPage);
     if(press&HidNpadButton_R)cheatCursor=std::min(count-1,cheatCursor+cheatPage);
     if(press&HidNpadButton_Up)cheatCursor=(cheatCursor+count-1)%count;
     if(press&HidNpadButton_Down)cheatCursor=(cheatCursor+1)%count;
     if(press&HidNpadButton_A){
       try{toggleCheat();}catch(...){say("The code could not be changed.");}
     }
     return;
   }
   if(mode==Mode::Settings){
     using S=ns2ui::Setting;
     if(press&HidNpadButton_B){mode=Mode::Library;saveUi();return;}
     if(press&shoulder){
       settingsTab=ns2ui::moveTab(settingsTab,(press&HidNpadButton_R)?1:-1);menu=0;noteUntil=0;return;
     }
     const auto& tab=ns2ui::settingsTabs[settingsTab];
     if(press&(HidNpadButton_Up|HidNpadButton_StickLUp))menu=(menu+tab.count-1)%tab.count;
     if(press&(HidNpadButton_Down|HidNpadButton_StickLDown))menu=(menu+1)%tab.count;
     const bool confirm=press&HidNpadButton_A;
     if(!(press&(HidNpadButton_A|HidNpadButton_Left|HidNpadButton_Right)))return;
     const int step=(press&HidNpadButton_Left)?-1:1;
     switch(tab.rows[menu]){
       case S::Theme:theme=(theme+int(std::size(themes))+step)%std::size(themes);break;
       case S::WaveMotion:waveMotion=!waveMotion;break;
       case S::Resolution:
         libraryResolution=(libraryResolution+3+step)%3;resolutionRejected=false;lastUiFrame=0;
         if(libraryResolution&&appletGetOperationMode()!=AppletOperationMode_Console)
           say("Higher UI resolution applies in docked mode only");
         break;
       case S::Screen:screenSize=(screenSize+3+step)%3;break;
       case S::Fps:showFps=!showFps;break;
       case S::Audio:sound=!sound;break;
       case S::Filter:bilinear=!bilinear;break;
       case S::ThreeD:
         enhanced=!enhanced;
         say(enhanced?"2x 3D rendering will apply at next game launch":"Native 3D rendering selected");break;
       case S::Touch:touchEnabled=!touchEnabled;touchGate.suspend();pendingTouch.clear();break;
       case S::Pair:if(confirm)pairControllers();return;
       case S::RefreshNas:if(confirm)refreshNas();return;
       case S::RescanCovers:if(confirm){art.clear();say("Cover cache refreshed");}return;
       default:return;
     }
     saveUi();return;
   }
   if(mode==Mode::Pause){
     constexpr int count=8;
     if(press&HidNpadButton_Up)menu=(menu+count-1)%count;
     if(press&HidNpadButton_Down)menu=(menu+1)%count;
     if(press&HidNpadButton_B || ((press&HidNpadButton_A)&&menu==0)){
       mode=Mode::Playing;deadline=now();audioStart();return;
     }
     if(menu==1&&(press&(HidNpadButton_A|HidNpadButton_Left|HidNpadButton_Right))){
       screenSize=(screenSize+((press&HidNpadButton_Left)?2:1))%3;return;
     }
     if(menu==2&&(press&(HidNpadButton_A|HidNpadButton_Left|HidNpadButton_Right))){
       topCrop=(topCrop+((press&HidNpadButton_Left)?3:1))%4;
       saveUi();
       say(topCrop?"Top crop applied to the game picture":"Top crop off");
       return;
     }
     if(press&HidNpadButton_A){
       if(menu==3||menu==4){
         try{say(cheatsUsed?"Saving is paused for this cheat session":state(menu==3)?(menu==3?"State saved":"State loaded"):"Save state unavailable");}
         catch(...){say("Save state could not be processed");}
       }
       if(menu==5){
         try{openCheats();}catch(...){say("Cheat catalog could not be opened.");}
       }
       if(menu==6){psx::reset();say("Game reset");}
       if(menu==7)stopGame();
     }
     return;
   }
   if(job==Job::Load){if(press&HidNpadButton_B)cancelTransfer=true;return;}
   if(press==HidNpadButton_B){if(exitConfirm.press(now()))quit=true;return;}
   if(press)exitConfirm.reset();
   if(press&HidNpadButton_Y){mode=Mode::Settings;settingsTab=0;menu=0;return;}
   if(press&HidNpadButton_X){scan();say("SD library refreshed");}
   if(press&HidNpadButton_Plus)grid=!grid;
   if(press&HidNpadButton_ZL){category=(category+3)%4;selected=0;rebuild();}
   if(press&HidNpadButton_ZR){category=(category+1)%4;selected=0;rebuild();}
   if(press&HidNpadButton_Minus){openSearch();return;}
   int delta=pageRepeat.step(held&HidNpadButton_L,held&HidNpadButton_R,now())*pageSize();
   if(delta)exitConfirm.reset();
   if(press&(HidNpadButton_Left|HidNpadButton_StickLLeft))delta=-1;
   if(press&(HidNpadButton_Right|HidNpadButton_StickLRight))delta=1;
   if(press&(HidNpadButton_Up|HidNpadButton_StickLUp))delta=grid?-4:-1;
   if(press&(HidNpadButton_Down|HidNpadButton_StickLDown))delta=grid?4:1;
   selected=ns2ui::move(selected,delta,shown.size());
   if((press&HidNpadButton_StickR)&&!shown.empty()){
     const auto key=shown[selected].id;if(!favorites.erase(key))favorites.insert(key);rebuild();say("Favourites updated");
   }
   if(press&HidNpadButton_A)choose();
 }
 void openSearch(){
   exitConfirm.reset();
   touchGate.suspend();pendingSearch=false;pendingTouch.clear();
   SwkbdConfig keyboard;
   if(R_FAILED(swkbdCreate(&keyboard,0))){say("Could not open the system keyboard");return;}
   swkbdConfigMakePresetDefault(&keyboard);
   swkbdConfigSetHeaderText(&keyboard,"Search PlayStation games");
   swkbdConfigSetInitialText(&keyboard,query.c_str());
   swkbdConfigSetStringLenMax(&keyboard,40);
   char value[192]{};
   const Result result=swkbdShow(&keyboard,value,sizeof value);
   swkbdClose(&keyboard);
   // Consume applet-close buttons before returning to library input.
   sampleControllers(true);
   if(R_SUCCEEDED(result)){query=value;selected=0;rebuild();}
 }
 void readTouch(u64 pressed) {
   if(!touchEnabled || mode!=Mode::Library || job!=Job::None || pressed){
     touchGate.suspend();pendingSearch=false;pendingTouch.clear();return;
   }
   HidTouchScreenState state{};
   if(hidGetTouchScreenStates(&state,1)==0)return;
   if(state.count)exitConfirm.reset();
   int x=0,y=0,row=-1;
   if(state.count==1){
     x=std::clamp(static_cast<int>(state.touches[0].x),0,W-1);
     y=std::clamp(static_cast<int>(state.touches[0].y),0,H-1);
     row=ns2ui::hitSearch(x,y)?ns2ui::searchTouchId:ns2ui::rowAt(selected,grid,shown.size(),x,y);
   }
   // The previous frame only queued the game. Do not start the emulator inside
   // touch hit-testing or with an active/multi-touch sample.
   if(pendingSearch){
     pendingSearch=false;
     if(!state.count){openSearch();return;}
   }
   if(!pendingTouch.empty()){
     auto next=std::move(pendingTouch);pendingTouch.clear();
     if(!state.count&&!shown.empty()&&shown[selected].id==next){choose(true);return;}
   }
   auto event=touchGate.sample(state.count,x,y,row,now());
   if(event.action==ns2ui::TouchAction::PageNext||event.action==ns2ui::TouchAction::PagePrevious){
     const int step=event.action==ns2ui::TouchAction::PageNext?pageSize():-pageSize();
     selected=ns2ui::move(selected,step,shown.size());
     const string msg=string("touch swipe; ")+(grid?"grid":"list")+"; games="+std::to_string(shown.size())+"; selection="+std::to_string(selected)+"\n";
     writeSafe(home+"/navigation.log",msg.data(),msg.size());return;
   }
   if(event.row==ns2ui::searchTouchId){
     if(event.action==ns2ui::TouchAction::Select||event.action==ns2ui::TouchAction::Launch){
       pendingSearch=true;touchGate.suspend();
     }
     return;
   }
   if(event.row>=0&&event.row<static_cast<int>(shown.size())){
     selected=event.row;
     if(event.action==ns2ui::TouchAction::Launch)pendingTouch=shown[selected].id;
   }
 }
 void restore(){
   std::ifstream f(home+"/enhanced-ui.txt");string line;
   if(std::getline(f,line)){
     const auto c=ns2ui::UiConfig::parse(line,std::size(themes));
     grid=c.grid;sound=c.sound;theme=c.theme;touchEnabled=c.touch;screenSize=c.screen;
     bilinear=c.bilinear;showFps=c.fps;topCrop=c.topCrop;enhanced=c.enhanced;waveMotion=c.waveMotion;
   }
   int total=0;while(total++<256&&std::getline(f,line)){
     if(line.size()>2048)continue;
     if(line.rfind("F ",0)==0)favorites.insert(line.substr(2));
     if(line.rfind("R ",0)==0&&recent.size()<64)recent.push_back(line.substr(2));
   }
 }
 void saveUi(){
   string out=ns2ui::UiConfig{grid,sound,touchEnabled,bilinear,showFps,theme,screenSize,topCrop,enhanced,waveMotion}.line()+"\n";
   auto put=[&](const string& id,const char* prefix){if(id.find('\n')==string::npos&&out.size()<65536)out+=prefix+id+"\n";};
   for(const auto& f:favorites)put(f,"F ");for(const auto& r:recent)put(r,"R ");
   writeSafe(home+"/enhanced-ui.txt",out.data(),out.size());
 }
 bool openFramebuffer(ns2ui::UiPixels next){
   if(fbUp){framebufferClose(&fb);fbUp=false;}
   fb=Framebuffer{};
   if(R_FAILED(framebufferCreate(&fb,nwindowGetDefault(),next.w,next.h,PIXEL_FORMAT_RGBA_8888,2)))return false;
   fbUp=true;
   if(R_FAILED(framebufferMakeLinear(&fb))){framebufferClose(&fb);fbUp=false;return false;}
   pixels=next;lastUiFrame=0;return true;
 }
 bool syncFramebuffer(){
   const bool docked=appletGetOperationMode()==AppletOperationMode_Console;
   auto want=ns2ui::libraryPixels(libraryResolution,docked,core||job==Job::Load,resolutionRejected);
   if(want.w==pixels.w&&want.h==pixels.h&&fbUp)return true;
   if(openFramebuffer(want))return true;
   if(want.standard())return false;
   resolutionRejected=true;
   mark("requested high-resolution library framebuffer failed; retrying standard");
   say("Display mode unavailable; using standard resolution");
   return openFramebuffer({W,H});
 }
 int run(){
   fsUp=R_SUCCEEDED(romfsInit());if(!fsUp)return 1;
   mkdir("sdmc:/switch",0777);mkdir(home.c_str(),0777);mkdir(saves.c_str(),0777);mkdir(coverdir.c_str(),0777);mkdir(biosdir.c_str(),0777);mkdir(cacheDir.c_str(),0777);
   mkdir("sdmc:/roms",0777);mkdir("sdmc:/roms/ps1",0777);
   if(FT_Init_FreeType(&ft)||FT_New_Face(ft,"romfs:/OpenSans-Regular.ttf",0,&face)){
     mark("font unavailable");return 2;
   }
   if(FT_New_Face(ft,"romfs:/OpenSans-Semibold.ttf",0,&wordmarkFace))wordmarkFace=nullptr;
   if(!openFramebuffer({W,H})){mark("framebuffer create failed");return 3;}
   padConfigureInput(2,HidNpadStyleSet_NpadStandard);
   padInitialize(&pads[0],HidNpadIdType_No1,HidNpadIdType_Handheld);
   padInitialize(&pads[1],HidNpadIdType_No2);hidInitializeTouchScreen();
   restore();scan();sampleControllers(true);
   while(appletMainLoop()&&!quit){
     poll();const u64 pressed=sampleControllers(),held=previousUi;
     if(!core)sampleBadge(held);
     input(pressed,held);readTouch(pressed);
     if(!syncFramebuffer()){mark("framebuffer resize failed");return 4;}
     const u64 stamp=now();
     if(!pixels.standard()&&lastUiFrame&&stamp-lastUiFrame<1000000000ULL/ns2ui::refreshHz(pixels)){
       svcSleepThread(3000000);continue;
     }
     lastUiFrame=stamp;
     u32 pitch=0;buf=static_cast<uint32_t*>(framebufferBegin(&fb,&pitch));
     if(!buf&&!pixels.standard()){
       resolutionRejected=true;mark("high-resolution framebuffer did not produce a buffer; retrying standard");
       say("Display mode unavailable; using standard resolution");
       if(!openFramebuffer({W,H}))return 4;
       buf=static_cast<uint32_t*>(framebufferBegin(&fb,&pitch));
     }
     if(!buf)break;stride=pitch/4;
     if(core){
       const auto& image=psx::picture();
       if(image.w&&image.h){
         const auto r=ns2ui::gameRect(screenSize,image.w,image.h);
         rect(0,0,W,r.y,0x070b11);rect(0,r.y+r.h,W,H-r.y-r.h,0x070b11);
         rect(0,r.y,r.x,r.h,0x070b11);rect(r.x+r.w,r.y,W-r.x-r.w,r.h,0x070b11);
         auto* target=buf+r.y*stride+r.x;
         const int trim=ns2ui::topCropRows(topCrop,image.h);
         const auto* source=image.pixels.data()+static_cast<size_t>(trim)*image.w;
         const int visibleH=static_cast<int>(image.h)-trim;
         if(bilinear)bilinearScale.draw(source,image.w,visibleH,target,stride,r.w,r.h);
         else gameScale.draw(source,image.w,visibleH,target,stride,r.w,r.h);
       }else rect(0,0,W,H,0x070b11);
       if(mode==Mode::Pause)drawMenu(true);else if(mode==Mode::Cheats)drawCheats();else if(mode==Mode::Playing&&frames>0){drawLaunchHint();drawFps();}
     } else {drawLibrary();if(mode==Mode::Settings)drawMenu(false);}
     framebufferEnd(&fb);
   }
   saveUi();return 0;
 }
 ~App(){
   if(job!=Job::None){cancelTransfer=true;threadWaitForExit(&worker);threadClose(&worker);}
   if(core){battery();audioStop();psx::close();mark("clean exit from game");}
   cleanCache();dropCache();
   if(socketUp)socketExit();
   if(fbUp)framebufferClose(&fb);
   if(wordmarkFace)FT_Done_Face(wordmarkFace);
   if(face)FT_Done_Face(face);
   if(ft)FT_Done_FreeType(ft);
   if(fsUp)romfsExit();
 }
};
}
int main(){static App app;try{return app.run();}catch(...){mark("unhandled frontend exception");return 5;}}
