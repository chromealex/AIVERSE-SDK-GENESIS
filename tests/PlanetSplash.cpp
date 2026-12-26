// What drops do where they land (examples/planet/Splash.h), against drops seen in the laboratory and in the rain.
#include "../examples/planet/Splash.h"
#include <cstdio>
#include <cstdlib>

using namespace genesis::planet;
static void within(const char* what, double x, double lo, double hi) { if (x>=lo && x<=hi) return; std::printf("FAIL %s: %g (%g to %g)\n",what,x,lo,hi); std::exit(1); }
int main() {
    const auto earth=Clime::of("earth",101325,9.80665,990,-19,36,15); const auto s=Splash::of(earth.air,2,6.5,9.8,1.2,Splash::Pool);
    within("radius of a crown, m",s.wide,.004,.009); within("height, m",s.tall,.002,.009); within("it stands, s",s.lasts,.03,.1); within("rings, m/s",s.ring,.22,.24); within("from crest to crest, m",s.wave,.016,.018);
    double top=0; for (double t=0;t<.5;t+=.005) top=std::max(top,s.height(t,9.8)); within("droplets fly so high, m",top,.02,.12); within("and are back",s.height(.4,9.8),-9,0); within("drops a square metre a second in 10 mm/h",Splash::many(10,2),400,1000);
    const auto fine=Splash::of(earth.air,.4,1.6,9.8,1.2,Splash::Pool); within("a drizzle does not splash",fine.bits,0,0);
    const auto sand=Splash::of(earth.air,2,6.5,9.8,1.2,Splash::Soil), rock=Splash::of(earth.air,2,6.5,9.8,1.2,Splash::Stone); within("sand drinks most of the crown",sand.tall/s.tall,.1,.6); within("off a rock they fly flat",rock.up,.2,.6); within("and faster",rock.throws/s.throws,1.1,2);
    const auto titan=Clime::of("titan",146700,1.352,1000,-181,-178,-179); const auto slow=Splash::of(titan.air,9,1.6,1.352,5.4,Splash::Pool); within("on Titan the crown stands longer",slow.lasts/s.lasts,2,20);
    std::puts("drops splash by their weight");
}
