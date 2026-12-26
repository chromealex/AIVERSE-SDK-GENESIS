// The light from below (Under.h): it has the colour of the texels of the ground, goes with the season and the rain, and changes without a jump.
#include "Under.h"
#include <cstdio>

namespace gu=genesis::world::under;
static int bad=0;
static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED: %s\n",what); } }
static bool near(const gu::Tone& a, const gu::Tone& b, float off=.004f) { for (std::size_t i=0;i<3;++i) if (std::fabs(a[i]-b[i])>off) return false; return true; }
static gu::Patch of(const gu::Tone& c, float grass=0, float trees=0) {
    std::uint8_t look[4]{}, kind[4]{}, form[4]{}; for (std::size_t i=0;i<3;++i) look[i]=std::uint8_t(std::lround(std::sqrt(c[i])*255)); kind[3]=std::uint8_t(std::lround(grass*255)); form[2]=std::uint8_t(std::lround(trees*255));
    gu::Patch p; for (int i=0;i<9;++i) p.add(look,kind,form); p.mean(); return p; }

int main() {
    const std::array<float,4> none{}; const gu::Tone red{.42f,.18f,.08f}, green{.05f,.10f,.02f}, lava{.03f,.03f,.03f};
    check(near(gu::seasoned(of(red),none,0),red),"red soil gives red light"); check(near(gu::seasoned(of(lava),none,0),lava),"lava gives hardly any");
    { gu::Patch p=of(red); const auto half=gu::Patch::between(p,of(lava),.5f); check(near(half.tone,gu::mix(red,lava,.5f)),"half way between two places is half of each"); }
    // Withered grass turns yellow and stays as bright; bare soil does not care.
    { const auto dry=gu::seasoned(of(green,1),{0,1,0,0},0); std::printf("meadow %.3f %.3f %.3f, withered %.3f %.3f %.3f\n",green[0],green[1],green[2],dry[0],dry[1],dry[2]); check(dry[0]>dry[1] && dry[1]>dry[2],"a withered meadow is straw"); check(near(gu::seasoned(of(red),{0,1,0,0},0),red),"soil without grass does not wither"); }
    { const auto snow=gu::seasoned(of(red),{1,0,0,0},0), wood=gu::seasoned(of(green,0,1),{1,0,0,0},0); check(near(snow,gu::kSnow),"snow is white whatever lies under it"); check(wood[1]<snow[1]*.6f && wood[1]>green[1]*2,"crowns stand out of the snow"); }
    { const auto wet=gu::seasoned(of(red),none,1); check(wet[0]<red[0]*.55f && wet[2]/wet[0]>red[2]/red[0],"wet soil is darker"); }
    // Snow does not lie on the sea, and its bed throws nothing up.
    { const std::uint8_t look[4]{150,140,120,0}, kind[4]{255,0,0,0}, form[4]{128,128,0,200}; gu::Patch p; p.add(look,kind,form); p.mean(); check(near(gu::seasoned(p,{1,0,0,0},1),gu::kSea),"the sea is dark over a light bed, in winter too"); }
    // On the way: no jump, and it comes to rest. Another body is there at once.
    { gu::Under u; check(!u.step(3,red,.02) && near(u.now,red,0),"a new body has its own ground at once"); bool goes=true; int n=0; float most=0; while (goes && n<1000) { const auto was=u.now; goes=u.step(3,gu::kSnow,1/60.); for (std::size_t i=0;i<3;++i) most=std::max(most,std::fabs(u.now[i]-was[i])); ++n; }
      std::printf("from red soil to snow: %d frames, the greatest step %.3f\n",n,most); check(!goes && near(u.now,gu::kSnow,0),"it comes to rest"); check(n<200 && most<.05f,"quick and without a jump"); }
    std::printf("%s\n",bad ? "under: broken" : "under: ok"); return bad!=0;
}
