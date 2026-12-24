// The armoured ball of Station.h without a picture: its forms where the page says they are, blocks one can neither fall through nor fly through.
#include "Station.h"
#include <cstdio>
#include <cstdlib>

using namespace genesis::world;
using genesis::planet::direction; using genesis::planet::normalize;
static void must(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"station: %s\n",what); std::exit(1); } }

int main() {
    const StationSpec spec; const double R=spec.radius, turn=genesis::planet::kPi/180; Station s([] {},[](int) -> const Air* { return nullptr; }); s.set(0,spec);
    // Armour everywhere but in the trenches and the dish; nothing on it is higher than a tower.
    double top=0, low=0; int blocks=0, bare=0;
    for (int i=0;i<40000;++i) { const double lat=(std::fmod(i*.61803398875,1.)-.5)*50+(i%2 ? 55 : -30), lon=std::fmod(i*137.507764,360.); const Vec d=direction(std::clamp(lat,-89.,89.),lon); const double h=s.heightAt(d); if (h<0) { low=std::min(low,h); continue; } top=std::max(top,h); ++(h>0 ? blocks : bare); }
    must(top>40 && top<190,"height of the towers"); must(blocks>2000 && bare>2000,"blocks and bare armour");
    const auto floor=[&](double lat, double lon) { double least=1e9; for (int i=0;i<60;++i) least=std::min(least,s.heightAt(direction(lat,lon+i*.0007))); return least; };
    const double trench=floor(0,62), run=floor(24,90), dish=floor(spec.lat,spec.lon);
    must(std::fabs(trench+spec.deep+spec.half*spec.half/(2*R))<20,"depth of the great trench"); must(std::fabs(run+spec.low)<2,"depth of the narrow trench"); must(std::fabs(dish+spec.rim+spec.bowl*.831+R*(1-std::cos(spec.dish*turn)))<60,"depth of the dish");
    must(s.heightAt(direction((spec.half+400)/R/turn,62))>-1 && s.heightAt(direction((spec.half-20)/R/turn,62))<-spec.deep*.9,"a wall between them");
    // In a trench the wall is nearer than the floor, and a flight across it ends there.
    const Vec eye=direction(0,62)*(R-900), north{0,1,0}; must(std::fabs(s.nearest(0,eye,0)-spec.half)<1e-6,"nearest wall");
    const double hit=s.solidHit(0,eye,north,1e5); must(std::fabs(hit-spec.half)<130,"the wall is solid"); must(s.solidHit(0,direction(40,200)*(R+5000),direction(40,200),1e5)<0,"nothing above");
    // Down on a roof: the ray ends where heightAt() says.
    int roofs=0; for (int i=0;i<4000 && roofs<50;++i) { const Vec d=direction(-40+i*.0021,150+i*.0013); const double h=s.heightAt(d); if (h<5) continue; ++roofs; const double t=s.solidHit(0,d*(R+h+30),d*-1,1e3); must(std::fabs(t-30)<.5,"a roof under the eye"); }
    must(roofs==50,"roofs");
    std::printf("towers up to %.0f m, trenches %.0f and %.0f m, dish %.0f m\n",top,-trench,-run,-dish);
}
