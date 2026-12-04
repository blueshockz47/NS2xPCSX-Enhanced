// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_smb.h"
#include <smb2/smb2.h>
#include <smb2/libsmb2.h>
#include <algorithm>
#include <cassert>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>

struct smb2_context {};
struct smb2fh {};
namespace {
std::vector<uint8_t> disc(2*1024*1024+160);
uint64_t revision=100, readBytes=0;
uint32_t largest=0;
bool disconnected=false, changeDuringCopy=false;
std::atomic<bool>* trigger=nullptr;
}
extern "C" {
smb2_context* smb2_init_context(){return new smb2_context;}
void smb2_destroy_context(smb2_context* s){delete s;}
void smb2_set_timeout(smb2_context*,int){}
void smb2_set_version(smb2_context*,smb2_negotiate_version){}
void smb2_set_security_mode(smb2_context*,uint16_t mode){assert(mode&SMB2_NEGOTIATE_SIGNING_REQUIRED);}
void smb2_set_sign(smb2_context*,int n){assert(n==1);}
void smb2_set_authentication(smb2_context*,int){}
void smb2_set_domain(smb2_context*,const char*){}
void smb2_set_password(smb2_context*,const char*){}
int smb2_connect_share(smb2_context*,const char*,const char*,const char*){return disconnected?-1:0;}
smb2dir* smb2_opendir(smb2_context*,const char*){return nullptr;}
void smb2_closedir(smb2_context*,smb2dir*){}
smb2dirent* smb2_readdir(smb2_context*,smb2dir*){return nullptr;}
smb2fh* smb2_open(smb2_context*,const char*,int){return new smb2fh;}
int smb2_close(smb2_context*,smb2fh* f){delete f;return 0;}
int smb2_fstat(smb2_context*,smb2fh*,smb2_stat_64* st){
 *st={};st->smb2_type=SMB2_TYPE_FILE;st->smb2_size=disc.size();st->smb2_mtime=revision;return 0;
}
uint32_t smb2_get_max_read_size(smb2_context*){return 1024*1024;}
int smb2_pread(smb2_context*,smb2fh*,uint8_t* buf,uint32_t count,uint64_t offset){
 assert(offset+count<=disc.size());
 std::memcpy(buf,disc.data()+offset,count);
 readBytes+=count;largest=std::max(largest,count);
 if(offset&&trigger)*trigger=true;
 if(offset&&changeDuringCopy){++revision;changeDuringCopy=false;}
 return count;
}
}
int main(){
 namespace fs=std::filesystem;
 using namespace ns2smb;
 std::memcpy(disc.data(),"MComprHD",8);disc[11]=124;disc[15]=5;
 fs::create_directory("sdmc:");
 const Config cfg{"127.0.0.1","games","","test","test",""};
 DiscStamp stamp;bool reused=true;
 std::atomic<uint64_t> copied{0},total{0};std::atomic<bool> cancel{false};
 auto copy=[&](const char* dest,const CachedDisc* cache){
   readBytes=0;
   return download_game(cfg,"Game.chd",dest,&copied,&total,&cancel,cache,&stamp,&reused);
 };
 assert(copy("sdmc:/one.chd",nullptr)&&!reused&&stamp.size==disc.size());
 assert(largest==1024*1024&&readBytes==disc.size()&&copied==total);
 const CachedDisc first{"sdmc:/one.chd",stamp};
 assert(copy("sdmc:/two.chd",&first)&&reused&&readBytes==40&&!fs::exists("sdmc:/two.chd"));
 disconnected=true;
 assert(!copy("sdmc:/two.chd",&first)&&!reused&&fs::exists(first.path));
 disconnected=false;
 ++revision;
 assert(copy("sdmc:/two.chd",&first)&&!reused&&readBytes==disc.size());
 CachedDisc second{"sdmc:/two.chd",stamp};
 std::fstream(second.path,std::ios::in|std::ios::out|std::ios::binary).put('X');
 assert(copy("sdmc:/three.chd",&second)&&!reused&&readBytes==disc.size());
 CachedDisc third{"sdmc:/three.chd",stamp};
 fs::resize_file(third.path,500);
 assert(copy("sdmc:/four.chd",&third)&&!reused&&readBytes==disc.size());
 trigger=&cancel;
 assert(!copy("sdmc:/cancel.chd",nullptr)&&!fs::exists("sdmc:/cancel.chd.part")&&!fs::exists("sdmc:/cancel.chd"));
 trigger=nullptr;cancel=false;
 changeDuringCopy=true;
 assert(!copy("sdmc:/change.chd",nullptr)&&!fs::exists("sdmc:/change.chd.part")&&!fs::exists("sdmc:/change.chd"));
 std::cout<<"SMB transfer fixture: cold copy, 40-byte cache hit, invalidation, disconnect and cancellation passed\n";
}
