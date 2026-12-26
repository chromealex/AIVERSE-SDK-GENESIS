#pragma once
// GENESIS, homes that grow: a people that makes its walls out of its own body has no plan and no builder. Each of them, where it is, needs a place, breathes, is warm, and
// leaves a little matter behind. What comes of it is a comb of living matter with free ways for air in it, and its shape is nobody's: nothing here knows a tower, a mound, a
// chimney, a hall or a wall.
//
//   Colony who{body,20000};  Place where=shelter::place(...);          // Shelter.h: bodies, weather, ground
//   const auto n=accrete::grow(where,who,seed);                        // some seconds: done ahead and kept
//   n.verdict                                                          // how high, how warm, how much bad air, how far from breaking
//   accrete::mass(n,seed)                                              // Mass.h, for a scene
//
// A cell of the block is much larger than a body: untouched ground, open air, a free way, or comb. Comb is matter and rooms together; `solid` says how much of it is matter.
// One turn of the growth:
//   breath   what they breathe out and the heat they make spread through comb, ways and ground to the open air (two steady fields)
//   opens    where the air is bad or it is too hot, the comb is taken away where most of it streams through already, from the free side inwards, as a river cuts back
//   bears    weight, storm and shaking on the elastic body of all cells (Cells.h); comb that bears much grows thick, comb that bears nothing grows thin
//   settles  those who were born go where a year costs least: the way, the climb, making and mending, digging, heat and cold, bad air, ground taken, an overloaded foot
//
// Rough: comb as one stuff (Gibson and Ashby: strength as solid^1.5, stiffness as solid^2); ways smaller than a cell as a share of it; the draught of a warm way as one number for all of them; what discomfort costs in
// hours are estimates. The same numbers give the same home. No engine, no files.
#include "Cells.h"

namespace aiverse::genesis::accrete {
using shelter::Body; using shelter::Place; using cells::Block; inline constexpr double kPi=shelter::kPi;

/// Matter they give off: of the matter itself, not of the comb.
struct Give { fabric::Kind kind=fabric::Kind::Living; double dense=1300, press=30e6, pull=8e6, stiff=3, leads=.35, hours=.35, lasts=60; };      // Pa, GPa, W/(m K); hours of food and work a kg; lasts: years, then it is made again
struct Colony { Body body; double people=2000; Give give; double lowC=16, highC=32, foul=.02, day=.6, patience=60, landHours=.02; bool lifts=false; double workM2=0; int turns=48; };      // lowC..highC: where they need neither fire nor sweat; foul: share of what they breathe out in the air they still work well in; day: times each goes out and back a day; landHours: a year for a m2 of ground taken, what others would have had from it: crowded(); lifts: something carries them up; workM2: floor for each besides where it sleeps: workshops, stores, wards; Tall.h takes 25 for us
/// What a m2 of ground is worth where each has so many of them to live off: all the work of a year comes from there.
inline double crowded(double m2) { return 2200/std::max(m2,1.); }
enum : std::uint8_t { kFree=0, kSoil=1, kRock=2, kComb=3 }; inline constexpr int kGrades=8;      // from kComb on: comb, thin to thick

struct Verdict { double people=0, wideM=0, highM=0, deepM=0, room=0, solid=0, ways=0, footM2=0, skinM2=0, warmC=0, hotC=0, foul=0, foulest=0, kg=0, worst=0, over=0, walkM=0; int combs=0; };      // room: m3 of free comb for each; solid, ways: shares; foul: mean, against what they stand; worst: load against strength
struct Nest { Block block; cells::Site site; std::vector<float> warm, foul, load; std::vector<std::uint16_t> born; Verdict verdict; std::array<double,kGrades> solid{}; };

namespace detail {
inline double luck(std::uint64_t s, std::uint64_t k) { std::uint64_t z=s*0x9e3779b97f4a7c15ull+k*0xd1342543de82ef95ull+0x632be59bd9b4e019ull; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return double((z^z>>31)>>11)*0x1p-53; }
/// Room each needs: to lie, and as much again to pass by and to work.
inline double room(const Body& b, double workM2=0) { return (2*b.lie()+workM2)*b.heightM*1.15; }
/// Thin comb is as thin as walls round one body can be made; thick comb leaves half of it.
inline double solid(const Body& b, int grade) { const double thin=std::clamp(3*.02*b.heightM/(1.2*b.heightM),.03,.2); return thin*dmath::pow(.62/thin,double(grade)/(kGrades-1)); }
/// A steady field: spreads with `lets` through the sides of cells, `source` in each, nothing outside. Red and black in turns, from what it was.
inline void spread(const Block& b, const std::vector<float>& lets, const std::vector<float>& skin, const std::vector<float>& source, std::vector<float>& u, int sweeps) {
    const int side[6]{1,-1,b.nx,-b.nx,b.nx*b.ny,-b.nx*b.ny}; for (int t=0;t<sweeps*2;++t) for (int z=1;z<b.nz-1;++z) for (int y=1;y<b.ny-1;++y) for (int x=1+((z+y+t)&1);x<b.nx-1;x+=2) { const int i=b.at(x,y,z); if (lets[std::size_t(i)]<=0) { u[std::size_t(i)]=0; continue; }
        double all=0, in=source[std::size_t(i)]; for (int d:side) { const auto j=std::size_t(i+d); const double a=lets[std::size_t(i)], e=lets[j]; const double g=e<0 ? skin[std::size_t(i)] : e>0 ? 2*a*e/(a+e) : 0; all+=g; if (e>0) in+=g*u[j]; } if (all>0) { const double v=in/all; u[std::size_t(i)]=float(u[std::size_t(i)]+1.6*(v-u[std::size_t(i)])); if (u[std::size_t(i)]<0) u[std::size_t(i)]=0; } }
}
} // namespace detail

/// Lets a people grow its home. No cell of it was put anywhere by whoever calls.
inline Nest grow(const Place& p, const Colony& who, std::uint64_t seed, int most=9000) {
    using namespace detail; Nest n; const Body& B=who.body; const double need=room(B,who.workM2), g=p.gravity;
    for (int k=0;k<kGrades;++k) n.solid[std::size_t(k)]=solid(B,k); const double c=std::max(B.heightM*1.3,std::cbrt(who.people*need/.8/most)); const double c3=c*c*c;
    // Ways too small for these cells: as much of the comb as keeps its middle from growing hotter than its sides by 4 K. Wide cells need them, narrow ones do not.
    const double airy=p.airDense*1005, mix=.012*std::max(B.walkMps,.3)*B.heightM, flue=.25*B.heightM*1.2; const double small=std::clamp((B.watts/need*c*c/32-airy*mix)/(airy*flue),0.,.35);
    // ----- the block: as wide as a flat home of these people would be, no more
    const int want=int(std::ceil(who.people*need/.8/(1-small)/c3)), half=std::clamp(int(1.5*std::cbrt(double(want))+4),8,30), up=std::clamp(int(1.9*std::cbrt(double(want))+4),10,48), down=std::clamp(int(.8*std::cbrt(double(want))+3),4,16);
    Block& b=n.block; b.nx=b.ny=2*half+1; b.nz=up+down; b.ground=down; b.c=c; b.soil=std::min(down,int(p.soilM/c+.5)); b.s.resize(std::size_t(b.size())); const int sheet=b.nx*b.ny, N=b.size(); for (int i=0;i<N;++i) b.s[std::size_t(i)]=std::uint8_t(b.born(i/sheet));
    cells::Site& s=n.site; s.place=p; s.body=B; const auto soil=cells::stuffs({},c); s.have={soil[0],soil[1]}; const auto& G=who.give;
    for (int k=0;k<kGrades;++k) { const double q=n.solid[std::size_t(k)]; cells::Stuff m; m.kind=G.kind; m.fill=q; m.thick=q*c; m.tight=true; m.press=.6*G.press*dmath::pow(q,1.5); m.pull=.6*G.pull*dmath::pow(q,1.5); m.stiff=std::max(.002,G.stiff*q*q); m.leads=G.leads*q+.03*(1-q); m.hours=G.hours; m.lasts=G.lasts; m.dense=G.dense*q+(1-q)/need*B.kg*4; s.have.push_back(m); }      // with everyone in it, and three times their weight of food and goods
    const auto live=[&](int i) { return b.s[std::size_t(i)]>=kComb; }; const auto roomy=[&](int i) { return live(i) ? (1-n.solid[std::size_t(b.s[std::size_t(i)]-kComb)])*(1-small)*c3/need : 0; };
    std::vector<std::uint8_t> way(std::size_t(N),0); std::vector<float> lets(static_cast<std::size_t>(N)), skin(static_cast<std::size_t>(N)), src(static_cast<std::size_t>(N)); n.warm.assign(std::size_t(N),0); n.foul.assign(std::size_t(N),0); n.load.assign(std::size_t(N),0); n.born.assign(std::size_t(N),0);      // way: free and part of the home
    const int side[6]{1,-1,b.nx,-b.nx,sheet,-sheet}; const auto inside=[&](int i) { const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; return x>0 && y>0 && z>0 && x<b.nx-1 && y<b.ny-1 && z<b.nz-1; };
    const double breath=B.watts*4.8e-8, bad=who.foul*std::min(1.,p.oxygen/.21); cells::Fields f; double excess=8, tallest=1; std::vector<float> hot(std::size_t(N),0);
    b.s[std::size_t(b.at(half,half,down))]=kComb+2; n.born[std::size_t(b.at(half,half,down))]=1;
    const auto fields=[&](int sweeps) {
        // Warm air in a free way rises as in any flue; the higher the home and the warmer, the faster.
        const double draught=std::min(6.,.35*std::sqrt(2*g*tallest*std::max(excess,.5)/(273+p.warmC)))+.08*p.windMps; 
        for (int pass=0;pass<2;++pass) { for (int i=0;i<N;++i) { const auto k=std::size_t(i); const int m=b.s[k]; if (m>=kComb) { const double q=n.solid[std::size_t(m-kComb)], air=(mix+small*flue)*(1-q); lets[k]=float(pass ? s.have[std::size_t(m-1)].leads+airy*air : air); src[k]=float(roomy(i)*(pass ? B.watts : breath)/c); skin[k]=float(pass ? 1/(1/8.+.05*c/std::max(double(lets[k]),1e-6))*c : (.1*(mix+small*flue)+.001*p.windMps)*(1-q)); }      // through its own skin comb breathes little
            else if (m) { lets[k]=float(pass ? 1.5 : 0); src[k]=0; skin[k]=float(pass ? 8*c : 0); } else if (way[k]) { const double a=draught*c*.25; lets[k]=float(pass ? airy*a : a); src[k]=0; skin[k]=float(2*lets[k]); } else { lets[k]=-1; src[k]=0; skin[k]=0; } }
            spread(b,lets,skin,src,pass ? hot : n.foul,sweeps); }
        double sum=0, all=0; for (int i=0;i<N;++i) { n.warm[std::size_t(i)]=float(p.warmC+hot[std::size_t(i)]); if (live(i)) { sum+=hot[std::size_t(i)]; ++all; } } excess=all ? sum/all : 0; };
    // What hangs together with nothing that stands on the ground falls, and is gone.
    std::vector<std::uint8_t> held_(static_cast<std::size_t>(N)); std::vector<int> row; const auto fall=[&] { std::fill(held_.begin(),held_.end(),std::uint8_t(0)); row.clear(); for (int i=0;i<sheet;++i) { held_[std::size_t(i)]=1; row.push_back(i); } for (std::size_t q=0;q<row.size();++q) { const int i=row[q], x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; const bool in[6]{x<b.nx-1,x>0,y<b.ny-1,y>0,z<b.nz-1,z>0}; for (int k=0;k<6;++k) if (in[k]) { const auto j=std::size_t(i+side[k]); if (b.s[j] && !held_[j]) { held_[j]=1; row.push_back(int(j)); } } } for (int i=0;i<N;++i) if (live(i) && !held_[std::size_t(i)]) b.s[std::size_t(i)]=0; };
    const auto stress=[&](int turns, double& worst) { fall(); const double o=cells::detail::stands(s,b,f,turns,worst); n.load=f.load; worst=0; for (int i=0;i<N;++i) if (live(i)) worst=std::max(worst,double(n.load[std::size_t(i)])); return o; };
    const auto trouble=[&](int i) { return std::max(double(n.foul[std::size_t(i)])/bad,(n.warm[std::size_t(i)]-who.highC)/6.); };
    const double year=365*who.day/3600, spare=3*B.watts*.25; double worst=0; std::vector<std::pair<double,int>> list; std::vector<float> under(static_cast<std::size_t>(sheet)); 
    const int last=who.turns+8; for (int t=1;t<=last;++t) {      // the last ones only put right what is wrong
        const double crowd=who.people*dmath::pow(std::min(1.,double(t)/who.turns),1.6)+4; fields(t<4 ? 30 : 14);
        // ----- opens
        double sick=0; for (int i=0;i<N;++i) if (live(i) && trouble(i)>1) sick+=1; list.clear(); if (sick>0) for (int i=0;i<N;++i) if (live(i) && inside(i)) { int free=0, ways_=0; double stream=0; for (int d:side) { const auto j=std::size_t(i+d); if (!b.s[j]) { ++free; ways_+=way[j]; } else if (live(int(j))) stream+=std::max(0.f,n.foul[j]-n.foul[std::size_t(i)])/bad+std::max(0.f,n.warm[j]-n.warm[std::size_t(i)])/6; } if (free!=1 && !(free<4 && trouble(i)>1.3)) continue;      // one free side: a way goes on, it does not grow wide
            if (stream>.05) list.push_back({-stream*(1+.25*ways_)*(.9+.2*luck(seed+std::uint64_t(t),std::uint64_t(i))),i}); }
        std::sort(list.begin(),list.end()); for (std::size_t k=0;k<list.size() && double(k)<1+sick*.12;++k) { const int i=list[k].second; int free=0; for (int d:side) free+=!b.s[std::size_t(i+d)]; if (free!=1 && !(free<4 && trouble(i)>1.3)) continue; b.s[std::size_t(i)]=0; way[std::size_t(i)]=1; n.foul[std::size_t(i)]=0; }
        // ----- bears
        if (t%3==0 || t>=who.turns) { stress(30,worst); for (int i=0;i<N;++i) if (live(i)) { auto& m=b.s[std::size_t(i)]; const double l=n.load[std::size_t(i)]; if (l>.6) m=std::uint8_t(std::min(int(m)+(l>2 ? 2 : 1),kComb+kGrades-1)); else if (l<.2 && m>kComb) --m; } }
        std::fill(under.begin(),under.end(),0.f); for (int i=0;i<N;++i) if (b.s[std::size_t(i)]) { const auto k=std::size_t(i%sheet); if (n.load[std::size_t(i)]>.7 && (!live(i) || b.s[std::size_t(i)]==kComb+kGrades-1)) under[k]=std::max(under[k],n.load[std::size_t(i)]); }
        // ----- settles
        double held=0, cx=0, cy=0, all=0; tallest=c; for (int i=0;i<N;++i) if (live(i)) { held+=roomy(i); cx+=i%b.nx; cy+=i/b.nx%b.ny; ++all; tallest=std::max(tallest,(i/sheet-b.ground+1)*c); } if (all) { cx/=all; cy/=all; }
        // Free air that no open sky reaches through free cells is a way already; ways out must stay open.
        for (int round=0;round<8 && held<crowd;++round) { list.clear(); const double each=(1-n.solid[1])*(1-small)*c3/need; for (int i=0;i<N;++i) { if (live(i) || way[std::size_t(i)] || !inside(i)) continue; int beside=0, below=0; double T=0, F=0; bool mouth=false; for (int d:side) { const auto j=std::size_t(i+d); if (live(int(j))) { ++beside; T+=n.warm[j]; F+=n.foul[j]; } if (way[j]) mouth=true; if (d==-sheet && b.s[j]) below=1; } if (!beside || mouth) continue; const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; if (z>=b.ground && !below && beside<2) continue;      // nothing holds it
                T/=beside; F/=beside; const double h=(z-b.ground+.5)*c, far=std::hypot(x-cx,y-cy)*c, kg=n.solid[1]*G.dense*c3; const bool dig=b.s[std::size_t(i)]!=0; const double own=(6-beside)/6.; const double warm=p.warmC+(T-p.warmC)*(1-.35*own)+.15*own*p.sunK;
                double cost=year*2*(far/B.walkMps+(who.lifts ? std::fabs(h)/1.5 : B.kg*g*std::fabs(h)/spare));                                                                                 // out and back
                cost+=(kg*(G.hours+g*std::max(h,0.)/spare/3600)*(1/G.lasts+1/who.patience)+(6-beside)*c*c*.05*G.dense*G.hours/G.lasts*3)/each;                                        // made, and its skin kept whole
                if (dig) cost+=c3*(z>=b.ground-b.soil ? .6 : 9.)*(1+std::fabs(h)/20)*(70/B.kg)/who.patience/each;
                cost+=22*(std::max(0.,who.lowC-warm)+std::max(0.,warm-who.highC))+260*std::max(0.,F/bad-.7);                                                      // K, and bad air, in hours of a year
                if (dig ? z==b.ground-1 : z==b.ground || !live(i-sheet))      // nothing grows on ground that is hollow right under it
                    cost+=who.landHours*c*c/each; for (int w=-1;w<=1;++w) for (int e=-1;e<=1;++e) cost+=120*std::max(0.f,under[std::size_t((y+e)*b.nx+x+w)]-.7f)*(h>0 ? 1 : 0);
                list.push_back({cost*(.93+.14*luck(seed,std::uint64_t(i)*7919+std::uint64_t(t))),i}); }
            if (list.empty()) break; std::sort(list.begin(),list.end()); const std::size_t many=std::max<std::size_t>(1,std::min<std::size_t>(list.size()/6+1,std::size_t((crowd-held)/each)+1)); for (std::size_t k=0;k<many && k<list.size();++k) { const auto i=std::size_t(list[k].second); b.s[i]=kComb+1; n.born[i]=std::uint16_t(t); double T=0, F=0; int q=0; for (int d:side) if (live(int(i)+d) && n.born[std::size_t(int(i)+d)]<t) { T+=hot[std::size_t(int(i)+d)]; F+=n.foul[std::size_t(int(i)+d)]; ++q; } if (q) { hot[i]=float(T/q*.8); n.warm[i]=float(p.warmC+hot[i]); n.foul[i]=float(F/q*.8); } held+=each; } }
    }
    // What still breaks is made thicker where it can be; what stands on it is given up where it cannot.
    fields(80); double over=0; for (int t=0;t<90;++t) { over=stress(t ? 200 : 900,worst); if (worst<=.95) { over=stress(3000,worst); if (worst<=1) break; } for (int i=0;i<N;++i) if (live(i) && i/sheet>=b.ground) { int held=0; for (int d:side) held+=live(i+d); if (held<2 && n.load[std::size_t(i)]>.8) b.s[std::size_t(i)]=0; } for (int i=0;i<N;++i) if (live(i) && n.load[std::size_t(i)]>.8) { auto& m=b.s[std::size_t(i)]; if (m<kComb+kGrades-1) ++m; else for (int z=b.nz-1, gone=0;z>i/sheet;--z) { auto& q=b.s[std::size_t(z*sheet+i%sheet)]; if (q>=kComb) { q=0; if (++gone>t/15) break; } } } }
    // ----- what came of it
    auto& v=n.verdict; int x0=b.nx, x1=0, y0=b.ny, y1=0, lo=b.nz, hi=0; double free=0, solid_=0, ex=0, ey=0; v.worst=worst; v.over=over; for (int i=0;i<N;++i) { const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; free+=way[std::size_t(i)]; if (!live(i)) continue; ++v.combs; const double r=roomy(i); v.people+=r; ex+=x*r; ey+=y*r; solid_+=n.solid[std::size_t(b.s[std::size_t(i)]-kComb)]; v.kg+=n.solid[std::size_t(b.s[std::size_t(i)]-kComb)]*G.dense*c3; v.warmC+=r*n.warm[std::size_t(i)]; v.hotC=std::max(v.hotC,double(n.warm[std::size_t(i)])); v.foul+=r*n.foul[std::size_t(i)]/bad; v.foulest=std::max(v.foulest,n.foul[std::size_t(i)]/bad); x0=std::min(x0,x); x1=std::max(x1,x); y0=std::min(y0,y); y1=std::max(y1,y); lo=std::min(lo,z); hi=std::max(hi,z); if (z==b.ground) v.footM2+=c*c; for (int d:side) if (!b.s[std::size_t(i+d)]) v.skinM2+=c*c; }
    if (!v.combs) return n; ex/=v.people; ey/=v.people; for (int i=0;i<N;++i) if (live(i)) v.walkM+=roomy(i)*(std::hypot(i%b.nx-ex,i/b.nx%b.ny-ey)+std::abs(i/sheet-b.ground))*c/v.people; v.warmC/=v.people; v.foul/=v.people; v.solid=solid_/v.combs; v.ways=(free+small*v.combs)/(free+v.combs); v.wideM=std::max(x1-x0,y1-y0)*c+c; v.highM=(hi-b.ground+1)*c; v.deepM=std::max(0,b.ground-lo)*c; v.room=need; return n;
}
/// For a scene: comb as matter filled as much as it is solid, laid in the order it was born.
inline ::genesis::world::mass::Mass mass(const Nest& n, std::uint32_t seed) {
    using namespace ::genesis::world::mass; const auto& b=n.block; Mass m; m.seed=seed; m.make(b.c,-b.nx*b.c/2,-b.ny*b.c/2,-b.ground*b.c,b.nx,b.ny,b.nz); for (int i=0;i<b.size();++i) { const int k=b.s[std::size_t(i)]; Cell e; if (k>=kComb) { e.stuff=std::uint8_t(int(n.site.have[std::size_t(k-1)].kind)+1); e.fill=std::uint8_t(std::clamp(int(n.solid[std::size_t(k-kComb)]*255),6,255)); e.laid=n.born[std::size_t(i)]; } else if (!k && b.born(i/(b.nx*b.ny))) e.fill=std::uint8_t(Air::Way); m.cells[std::size_t(i)]=e; } return m;
}
} // namespace aiverse::genesis::accrete
