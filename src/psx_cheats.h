// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

namespace psxcheat {
inline constexpr size_t maxGroups=256, maxActive=8;
struct Entry {
 std::string label,code;
 std::vector<uint32_t> writes;
 bool active=false;
};
inline std::string serial(std::string_view raw) {
 if(raw.size()!=9||raw=="SLUS99999")return {};
 for(size_t i=0;i<raw.size();++i)
   if(i<4?(raw[i]<'A'||raw[i]>'Z'):(raw[i]<'0'||raw[i]>'9'))return {};
 return std::string(raw);
}
inline bool hex(std::string_view s,uint32_t& n){
 n=0;
 for(char c:s){
   unsigned d;
   if(c>='0'&&c<='9')d=c-'0';
   else if(c>='A'&&c<='F')d=c-'A'+10;
   else return false;
   n=(n<<4)|d;
 }
 return true;
}
inline bool addresses(std::string_view code,std::vector<uint32_t>& writes) {
 writes.clear();
 if(code.size()<13||code.size()>32*14-1||(code.size()+1)%14)return false;
 bool guarded=false;
 for(size_t i=0;i<code.size();i+=14){
   uint32_t addr,value;
   if(code[i+8]!='+'||(i&&code[i-1]!='+')||
      !hex(code.substr(i,8),addr)||!hex(code.substr(i+9,4),value))return false;
   const auto op=addr>>24, offset=addr&0xffffff;
   const bool cond16=op>=0xd0&&op<=0xd3,cond8=op>=0xe0&&op<=0xe3;
   const bool word=op==0x80||cond16, cond=cond16||cond8;
   if((!cond&&op!=0x30&&op!=0x80)||offset>=0x200000||
      (word&&(offset&1))||(!word&&value>255)||
      (cond&&(guarded||i+14>=code.size())))return false;
   if(!cond){writes.push_back(offset);if(word)writes.push_back(offset+1);}
   guarded=cond;
 }
 return !writes.empty();
}
inline bool overlaps(const Entry& a,const Entry& b){
 for(auto addr:a.writes)
   if(std::find(b.writes.begin(),b.writes.end(),addr)!=b.writes.end())return true;
 return false;
}
inline std::vector<Entry> load(const char* path,const std::string& id) {
 std::vector<Entry> out;
 if(serial(id).empty())return out;
 std::ifstream f(path,std::ios::binary);
 if(!f)return out;
 // Fixed buffer: malformed data cannot allocate an unbounded line.
 char buf[640];
 if(!f.getline(buf,sizeof buf)||std::string_view(buf)!="NS2XPCSX-CHEATS-1")return out;
 while(out.size()<maxGroups&&f.getline(buf,sizeof buf)){
   std::string_view row(buf);
   if(row.size()<12||row[9]!='\t')continue;
   const auto who=row.substr(0,9);
   if(who>id)break; // Catalog is sorted by serial.
   if(who!=id)continue;
   const auto tab=row.find('\t',10);
   if(tab==row.npos||tab==10||tab>170)continue;
   Entry e{std::string(row.substr(10,tab-10)),std::string(row.substr(tab+1)),{},false};
   if(addresses(e.code,e.writes))out.push_back(std::move(e));
 }
 return out;
}
}
