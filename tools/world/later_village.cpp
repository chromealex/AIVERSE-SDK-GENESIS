// The first villages of the same peoples for the sheet of late houses:  later_village ROW OUT-DIR BODIES-DIR [TRIALS] [SEED]
#include "peoples_draw.h"
#include <cstdlib>
int main(int c, char** v) { const int i=std::atoi(v[1]); const auto& r=peoples::rows()[std::size_t(i)]; const auto h=peoples::settle(r,std::uint64_t(c>5 ? std::atoi(v[5]) : 7),c>4 ? std::atoi(v[4]) : 8000); if (h.kept.plan.all.empty()) return 1; peoples::draw(h,r,std::uint64_t(i),std::string(v[2])+"/"+r.id,v[3]); std::printf("%s\tvillage\theads=%d\trooms=%zu\n",r.id,h.site.life.heads,h.kept.plan.all.size()); }
