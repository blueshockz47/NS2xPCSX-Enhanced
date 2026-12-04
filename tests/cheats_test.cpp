// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_cheats.h"
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
 assert(argc==2);
 std::vector<uint32_t> writes;
 assert(psxcheat::addresses("D0001234+5678+80001236+BEEF+301FFFFF+00FF",writes));
 assert((writes==std::vector<uint32_t>{0x1236,0x1237,0x1fffff}));
 for(const char* bad:{"801FFFFF+0001","30200000+0020","80001235+0001","30001234+01AB",
       "50000201+0001+80001234+0001","D0001234+5678","D0001234+5678+D0001236+BEEF+30001230+0001","80001234+00??"})
   assert(!psxcheat::addresses(bad,writes));
 const auto us=psxcheat::load(argv[1],"SCUS94900");
 assert(!us.empty()&&!us.front().active);
 assert(us.front().label=="Infinite Lives 'N. Sanity Beach' Stage");
 assert(psxcheat::load(argv[1],"SLUS99999").empty());
 assert(psxcheat::load(argv[1],"SCUS-94900").empty());
 assert(psxcheat::load(argv[1],"ZZZZ99999").empty());
 assert(!psxcheat::overlaps(us[0],us[1])&&psxcheat::overlaps(us[0],us[0]));
 std::cout<<"Built-in cheat matching, validation, defaults and overlap checks passed\n";
}
