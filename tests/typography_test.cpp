// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_typography.h"
#include <cassert>
#include <cstdio>
#include <string>
using namespace ns2ui;
int main() {
 std::size_t at=0;
 const std::string mixed=u8"Café – Pokémon 日本";
 assert(nextCodepoint(mixed,at)=='C');
 assert(nextCodepoint(mixed,at)=='a');
 assert(nextCodepoint(mixed,at)=='f');
 assert(nextCodepoint(mixed,at)==0xe9);
 assert(nextCodepoint(mixed,at)==' ');
 assert(nextCodepoint(mixed,at)==0x2013);
 at=0;
 const std::string invalid={char(0xf0),'A'};
 assert(nextCodepoint(invalid,at)==0xfffd&&nextCodepoint(invalid,at)=='A');
 FT_Library lib=nullptr; FT_Face regular=nullptr,semibold=nullptr;
 assert(!FT_Init_FreeType(&lib));
 assert(!FT_New_Face(lib,"assets/fonts/OpenSans-Regular.ttf",0,&regular));
 assert(!FT_New_Face(lib,"assets/fonts/OpenSans-Semibold.ttf",0,&semibold));
 assert(std::string(regular->family_name)=="Open Sans"&&std::string(semibold->family_name)=="Open Sans");
 for(int scale=1;scale<=3;++scale){
   const auto fixed=[&](FT_Face f,int size,std::string_view s,int w){
     const auto run=typeset(f,size*scale,s,w*scale);
     if(run.clipped)std::fprintf(stderr,"Clipped at %dx: %s\n",scale,std::string(s).c_str());
     assert(!run.clipped&&run.width<=w*scale&&run.count>0);
     return run.width;
   };
   const int brand=fixed(semibold,37,"NS2x",108)+fixed(semibold,37,"PCSX",117)+2*scale;
   assert(brand<=207*scale);
   fixed(semibold,18,"FAVOURITES",130);
   fixed(regular,18,"FAVOURITES",130);
   for(auto label:{"ALL GAMES","RECENT","NAS"})fixed(semibold,18,label,130);
   fixed(semibold,17,"ZL",33);fixed(semibold,17,"ZR",33);
   fixed(semibold,17,"L/R",47);
   fixed(semibold,17,"L + R + +",102);
   fixed(regular,18,"List view",99);
   fixed(regular,18,"Grid view",99);
   fixed(regular,16,"Tap to search",104);
   fixed(regular,21,"Docked library resolution",440);
   fixed(regular,21,"Press B again to exit",230);
   fixed(regular,19,"Standard (720p)",246);
   fixed(regular,22,u8"Café – Pokémon",682);
   const auto clipped=typeset(regular,18*scale,std::string(600,'W'),264*scale);
   assert(clipped.clipped&&clipped.width<=264*scale&&clipped.count>2);
   assert(clipped.entries[clipped.count-1].glyph==FT_Get_Char_Index(regular,0x2026));
   assert(FT_Get_Char_Index(regular,0xe9));
   assert(!FT_Load_Glyph(regular,FT_Get_Char_Index(regular,'A'),fontFlags));
   assert(!FT_Render_Glyph(regular->glyph,FT_RENDER_MODE_NORMAL));
   bool intermediate=false;
   for(unsigned y=0;y<regular->glyph->bitmap.rows;++y)
     for(unsigned x=0;x<regular->glyph->bitmap.width;++x){
       const auto a=regular->glyph->bitmap.buffer[y*regular->glyph->bitmap.pitch+x];
       intermediate|=a>0&&a<255;
     }
   assert(intermediate);
 }
 FT_Done_Face(semibold);FT_Done_Face(regular);FT_Done_FreeType(lib);
 std::puts("Open Sans: 720p, 1440p and 2160p widths, UTF-8, ellipsis, and grayscale antialiasing passed");
}
