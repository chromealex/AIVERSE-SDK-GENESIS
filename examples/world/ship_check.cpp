// Inside the warship without a picture (ShipRooms.h, ShipWay.h): doors meet, nobody walks through a wall or a shut door, the way in is free, the lift goes to every level,
// and only what can be seen is drawn.
#include "ShipWay.h"
#include <cstdio>
#include <cstdlib>
#include <random>

namespace genesis::world::ship {
using planet::length;
static void must(bool ok, const char* what, int i=-1) { if (!ok) { std::fprintf(stderr,"ship: %s (%d)\n",what,i); std::exit(1); } }

static void check() {
    const Crew::Able all=[](int) { return true; }, none=[](int) { return false; }; const double dt=1/60.;
    // A door is one place for both rooms that share it.
    for (int l=0;l<kLevelCount;++l) for (int i=0;i<kLevels[l].doors;++i) { const Way& w=kLevels[l].door[i]; const Door& d=kDoors[kRooms[w.room].kind]; const Point a=inShip(w.room,{d.x+1.6*d.side,d.high,0}), b=inShip(kLevels[l].corridor,{w.at,0,kPlane*w.side}); must(std::hypot(a.x-b.x,a.y-b.y,a.z-b.z)<.01,"a door in two places",w.room); must(Crew::levelOf(w.room)==l,"the level of a room",w.room); }
    // From outside: the hangars from below, the bridge from ahead, nothing from behind and above.
    { float shut[kLevelCount][6]{}; const auto sees=[&](Point p, std::vector<int> want) { return seen(p,shut,.0012)==want; }; must(sees({130,-600,0},{Hangar,Fighters}) && sees({-600,420,30},{Bridge}) && sees({-2500,900,0},{}) && sees({0,-3e6,0},{}),"what is seen from outside"); }
    // In: from below the opening to the deck, never nearer than half a metre to a wall of the hangar.
    for (const genesis::planet::Vec from:{genesis::planet::Vec{134.9,-460,0},{60,-420,120},{300,-380,-90},{480,-1700,0}}) {
        Crew c; c.enter(from,{0,1,0}); double near=1e9; int n=0; for (;c.room()<0 && n<3000;++n) { c.step(dt,all); if (c.room()<0) { const auto e=c.eye(); const Point p=inRoom(Hangar,{e.x,e.y,e.z}); must(p.y<4 || roomAt({e.x,e.y,e.z})==Hangar,"in through the ceiling"); if (p.y>-6) near=std::min(near,double(field(Hangar,vec3(float(p.x),float(p.y),float(p.z))))); } }
        std::printf("in after %.1f s, %.2f m from a wall\n",n*dt,near); must(c.room()==Hangar && near>.5,"the way in"); must(c.free(c.at())>.3,"stands free after the way in"); const auto s=c.seen(); must(s==std::vector<int>{Hangar} && !Crew::whole(s),"what is seen on the deck");
        c.to(Crew::kOut); for (n=0;!c.out() && n<3000;++n) c.step(dt,all); must(c.out() && c.eye().y<Crew::mouth().y-60,"the way out");
    }
    std::mt19937 dice(7); std::uniform_real_distribution<double> r(-1,1); int steps=0; double least=1e9;
    for (int i=0;i<kRoomCount;++i) {
        // Nothing can be drawn: every door stays shut, one stays where one is, however one runs.
        Crew c; const auto& s=Crew::stand(kRooms[i].kind); c.put(i,{s.x,s.y,s.z}); must(c.free(c.at())>.3,"stands free",i);
        for (int k=0;k<40;++k) { c.look(r(dice)*900,r(dice)*200); c.stroke(1,r(dice)*.4,0,k&1); for (int j=0;j<50;++j) { c.step(dt,none); ++steps; must(c.room()==i,"through a shut door",i); least=std::min(least,c.free(c.at())); } }
    }
    std::printf("%d steps, %.3f m from a wall at the nearest\n",steps,least); must(least>.02,"in a wall");
    // Straight through every door and back, and only the two rooms are drawn on the way.
    for (int l=0;l<kLevelCount;++l) for (int k=0;k<kLevels[l].doors;++k) {
        const Way& w=kLevels[l].door[k]; const int way=kLevels[l].corridor; Crew c; c.put(way,{w.at,1.7,0}); const auto side=inShip(way,{0,0,double(w.side)}), zero=inShip(way,{0,0,0}); const genesis::planet::Vec to{side.x-zero.x,0,side.z-zero.z}; c.look(-(std::atan2(-to.x,-to.z)-c.heading())/.0032,0);
        for (int j=0;j<60;++j) c.step(dt,all); c.stroke(1,0,0,false); int n=0; std::size_t most=0; while (c.room()==way && n++<400) { c.step(dt,all); most=std::max(most,c.seen().size()); } must(c.room()==w.room,"through an open door",w.room); must(most>=2 && most<=3,"how many rooms are drawn at a door",w.room);
        for (int j=0;j<10;++j) c.step(dt,all); c.stroke(-1,0,0,false); n=0; while (c.room()==w.room && n++<400) c.step(dt,all); must(c.room()==way,"and back",w.room);
    }
    // The lift: a button under the eye, a ride to each level, held while what is there cannot be drawn.
    { Crew c; c.put(kLevels[3].corridor,{.2,1.7,0}); for (int l=kLevelCount-1;l>=0;--l) { if (l==c.level()) continue; for (int j=0;j<60;++j) c.step(dt,all); must(c.press(l),"press",l); for (int j=0;j<600;++j) { c.step(dt,j<300 ? none : all); if (j==299) must(c.level()!=l,"the lift opens on what is not there",l); } for (int j=0;j<400;++j) c.step(dt,all); must(c.level()==l && c.room()==kLevels[l].corridor && !c.trip().on() && c.door()>=1,"a ride",l); } 
        must(c.buttonAt(c.axes().back*-1)>=-1,"the board"); }
    // At once to every room, by its stop.
    { Crew c; c.put(Hangar,{305,27.7,20}); for (int i=0;i<=kRoomCount;++i) { c.to(Crew::kRoom+i); for (int j=0;j<120;++j) c.step(dt,all); must(i==kRoomCount ? c.aboard() : c.room()==i && c.light()>=1,"to a stop",i); must(c.free(c.at())>.3,"stands free at a stop",i); } }
    std::printf("the ship is sound\n");
}
} // namespace genesis::world::ship
int main() { genesis::world::ship::check(); }
