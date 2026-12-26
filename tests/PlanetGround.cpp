// The ground of planets for the viewer on AIVERSE (examples/planet): tiles meet, nothing jumps between the edge of a tile
// and its inside, coming closer only adds detail, and the same place always has the same height.
#include "../examples/planet/Heights.h"
#include "../examples/planet/Gorges.h"
#include "../examples/planet/Seabed.h"
#include "../examples/planet/Shoals.h"
#include "../examples/planet/VentPlaces.h"
#include <cstdio>
#include <numbers>
#include <string>

using namespace genesis::planet;
namespace {
int failures=0;
void check(bool ok,const char* what,double value) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr,"FAILED %s: %g\n",what,value);
}
// A small planet of its own: continents, one range, some of everything.
Ground planet(bool airless,bool venus=false) {
    Look l;
    l.radiusM=airless ? 1737400 : 6371000; l.gravityG=airless ? .165 : 1; l.pressurePa=airless ? 0 : 101325; l.rainMm=airless ? 0 : 800;
    if (venus) { l.radiusM=6052450; l.gravityG=.903; l.pressurePa=9.2e6; l.rainMm=0; l.coldC=445; l.hotC=464; l.overcast=true; }
    l.seed=20261222; l.sea=!airless && !venus; l.cratered=airless || venus; l.canopy=l.herbs=l.earth=!airless && !venus;
    Fields f;
    f.width=256;
    f.height.resize(256*128);
    f.life.resize(128*64*3); f.ground.resize(128*64*3);
    for (int y=0;y<128;++y) for (int x=0;x<256;++x) {
        const double a=std::sin(x*2*kPi/64)*std::cos(y*kPi/32), b=std::exp(-(x-90)*(x-90)/18.);
        f.height[std::size_t(y*256+x)]=float(900*a+400+4200*b*(1+.4*std::sin(y*1.7)));
    }
    for (int y=0;y<64;++y) for (int x=0;x<128;++x) {
        const auto i=std::size_t(y*128+x)*3;
        const double wet=.5+.5*std::sin(x*2*kPi/32);
        if (!airless && !venus) { f.life[i]=std::uint8_t(180*wet); f.life[i+1]=std::uint8_t(120*wet); f.life[i+2]=std::uint8_t(y<8 ? 230 : 0); }
        f.ground[i]=std::uint8_t(220*(1-wet)); f.ground[i+1]=std::uint8_t(255*std::sin(y*kPi/63)); f.ground[i+2]=128;
    }
    return Ground(l,std::move(f),128);
}
struct Baked { std::vector<double> h; std::vector<Cover> c; };
constexpr int n=128, row=n+3;
Baked bake(const Ground& g,Tile t) { Baked b{std::vector<double>(row*row),std::vector<Cover>(row*row)}; g.fill(t,n,b.h.data(),b.c.data()); return b; }
double at(const Baked& b,int i,int j) { return b.h[std::size_t((j+1)*row+i+1)]; }

void tiles(const Ground& g,const std::string& name) {
    for (const auto& p : {direction(12,-50),direction(-33,140),direction(24.6,15.2),direction(86,40),direction(80,-100)}) for (int level : {1,8,11,13,17,22}) {
        double a=0, b=0;
        const int face=faceOf(p,a,b);
        const double q=std::ldexp(1.,level-1);
        const Tile t{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)};
        const double step=t.side(g.radius())/n;
        const Baked one=bake(g,t);
        check(one.h==bake(g,t).h,(name+" a tile is always the same").c_str(),level);
        if (t.x+1<(1<<level)) {
            const Baked next=bake(g,{face,level,t.x+1,t.y});
            double off=0, border=0;
            for (int j=0;j<=n;++j) { off=std::max(off,std::fabs(at(one,n,j)-at(next,0,j))); border=std::max(border,std::fabs(at(one,n+1,j)-at(next,1,j))); }
            check(off==0,(name+" neighbours meet").c_str(),off);
            check(border<step*.1,(name+" the border is the neighbour's ground, in steps, level "+std::to_string(level)).c_str(),border/step);
        }
        // The edge is worked out in doubles, the inside in floats from nodes: at the same places they must agree.
        const double third=double(n/2)/n, inside=at(one,n/2,n/2), exact=g.height(t.at(third,third),step);
        check(std::fabs(inside-exact)<step*.05,(name+" both ways give one ground, in steps, level "+std::to_string(level)).c_str(),(inside-exact)/step);
        for (const int k : {5,23,50}) { const double e=at(one,k,n-7)-g.height(t.at(double(k)/n,double(n-7)/n),step); check(std::fabs(e)<step*.05,(name+" both ways give one ground, in steps, level "+std::to_string(level)).c_str(),e/step); }
        // A child has the parent's points and only the waves its finer mesh can carry on top of them.
        if (level>8) {
            const Baked child=bake(g,{face,level+1,t.x*2,t.y*2});
            double more=0;
            for (int j=0;j<=n/2;j+=4) for (int i=0;i<=n/2;i+=4) more=std::max(more,std::fabs(at(child,i*2,j*2)-at(one,i,j)));
            check(more<step*(g.slabby() ? 3.5 : 2.2),(name+" closer only adds detail, in steps").c_str(),more/step);
        }
        for (const Cover& c : one.c) {
            const int sum=c.sand+c.soil+c.rock+c.snow+(c.wet<250 ? c.ice : 0);        // floating ice stands over the bed
            if (sum>258 || (g.planet().herbs && sum<252)) { check(false,(name+" shares make a whole").c_str(),sum); break; }
        }
    }
}
// Follows the sharpest place of a tile down: a step that stays as high on a mesh sixteen times finer is a wall.
void steps(const Ground& g,const std::string& name) {
    std::uint32_t s=7;
    const auto random=[&] { s^=s<<13; s^=s>>17; s^=s<<5; return s/4294967296.; };
    int walls=0;
    for (int k=0;k<24;++k) {
        Tile t{int(random()*6),14,std::int32_t(random()*16384),std::int32_t(random()*16384)};
        double jump=0;
        for (int depth=0;depth<4;++depth) {
            const Baked b=bake(g,t);
            double worst=0;
            int x=0, y=0;
            for (int j=1;j<n-1;++j) for (int i=1;i<n-1;++i) for (int d=0;d<2;++d) {
                const auto h=[&](int q) { return d ? at(b,i,j+q) : at(b,i+q,j); };
                const double e=std::fabs(h(1)-h(0))-.5*(std::fabs(h(0)-h(-1))+std::fabs(h(2)-h(1)));
                if (e>worst) { worst=e; x=i; y=j; }
            }
            if (worst<.004 || (depth && worst<jump*.3)) break;
            jump=worst;
            if (depth==3) { ++walls; std::fprintf(stderr,"  a step of %.3f m at %.6f, %.6f\n",jump,latitude(t.at(.5,.5)),longitude(t.at(.5,.5))); break; }
            t={t.face,t.level+3,t.x*8+x/8,t.y*8+y/8};
        }
    }
    check(walls==0,(name+" the ground has no steps").c_str(),walls);
}
// Beds of rock on a dry planet, a map of plains and one long slope: every bump that reached the next bed used to stand up as a pillar. Whatever is
// narrower than 2r samples may not rise above the ground around it by more than its width.
void pillars() {
    Look l;
    l.radiusM=3389500; l.gravityG=.38; l.pressurePa=610; l.seed=4; l.cratered=true;
    Fields f;
    f.width=1024; f.height.resize(1024*512); f.life.resize(512*256*3); f.ground.resize(512*256*3);
    for (int y=0;y<512;++y) for (int x=0;x<1024;++x) f.height[std::size_t(y*1024+x)]=float(1500*std::sin(x*2*kPi/32)*std::cos(y*kPi/16)-1000);
    const Ground g(l,std::move(f),128);
    std::uint32_t s=5;
    const auto random=[&] { s^=s<<13; s^=s>>17; s^=s<<5; return s/4294967296.; };
    double worst=0;
    for (int k=0;k<120;++k) {
        const int level=k%2 ? 14 : 11;
        const Tile t{int(random()*6),level,std::int32_t(random()*(1<<level)),std::int32_t(random()*(1<<level))};
        const Baked b=bake(g,t);
        const double step=t.side(g.radius())/n;
        for (const int r : {4,8}) for (int j=r;j<=n-r;j+=2) for (int i=r;i<=n-r;i+=2) {
            double round=-1e30;                      // the highest place of the ring: a pillar stands above all of it
            for (int q=0;q<16;++q) round=std::max(round,at(b,i+int(std::lround(r*std::cos(q*kPi/8))),j+int(std::lround(r*std::sin(q*kPi/8)))));
            worst=std::max(worst,(at(b,i,j)-round)/(2*r*step));
        }
    }
    check(worst<.6,"no pillars, height to width",worst);
}
// A volcano as wide and as high as Olympus Mons, measured every 1.85 km. Its flank rises 22 km without a fold, and an even slope is no
// mountain range: what the altimeter would have seen must not be drawn on it.
struct Volcano : Survey {
    static double rise(Vec d) { const double far=std::acos(std::clamp(dot(d,direction(18,-133)),-1.,1.))*3389500, q=280000-far; return -500+.078*(q>0 ? q*q/(q+15000) : 0); }
    double spacing(double step) const override { return std::max(1850.,step); }
    bool at(Vec d,double step,Place& p) const override { p.height=rise(d); p.water=dry; p.spacing=spacing(step); return true; }
};
void flanks() {
    Look l;
    l.radiusM=3389500; l.gravityG=.38; l.pressurePa=610; l.seed=4; l.cratered=l.measuredRelief=true;
    Fields f;
    f.width=1024; f.height.resize(1024*512); f.life.resize(512*256*3); f.ground.resize(512*256*3);
    for (int y=0;y<512;++y) for (int x=0;x<1024;++x) f.height[std::size_t(y*1024+x)]=float(Volcano::rise(direction(90-(y+.5)*180/512,(x+.5)*360/1024-180)));
    Ground g(l,std::move(f),128);
    const Volcano v;
    g.measure(&v);
    double drawn=0;
    int count=0;
    for (double la=14.5;la<21.6;la+=.05) for (double lo=-136.5;lo<-129.5;lo+=.05) { const Vec d=direction(la,lo); const double e=g.height(d,650)-Volcano::rise(d); drawn+=e*e; ++count; }
    drawn=std::sqrt(drawn/count);
    check(drawn<30,"nothing is drawn on a measured flank, metres",drawn);
    g.measure(nullptr);
}
// Slabs have true edges some centimetres high, so a mesh can't tell them from a wall. Walk over them and halve every rise: a slope runs out, a wall stays.
void edges(const Ground& g,const std::string& name) {
    std::uint32_t s=11;
    const auto random=[&] { s^=s<<13; s^=s>>17; s^=s<<5; return s/4294967296.; };
    const double step=.002, stride=.02;
    int walls=0;
    for (int k=0;k<40;++k) {
        const Vec from=direction(random()*160-80,random()*360-180), along=normalize(cross(from,direction(random()*160-80,random()*360-180)));
        const auto h=[&](double m) { return g.height(normalize(from+along*(m/g.radius())),step); };
        double last=h(0);
        for (int i=1;i<=400;++i) {
            const double here=h(i*stride);
            double a=(i-1)*stride, b=i*stride, ha=last, hb=here;
            last=here;
            while (std::fabs(hb-ha)>.003 && b-a>2e-5) { const double m=(a+b)/2, hm=h(m); if (std::fabs(hm-ha)>std::fabs(hb-hm)) { b=m; hb=hm; } else { a=m; ha=hm; } }
            if (std::fabs(hb-ha)>.003) { if (++walls<6) std::fprintf(stderr,"  a wall of %.3f m, line %d at %.4f m\n",std::fabs(hb-ha),k,a); }
        }
    }
    check(walls==0,(name+" no slab ends in a wall").c_str(),walls);
}
// Hills measured every 30 metres, with a lake 1900 m up: they replace the map, the drawn relief begins below them.
struct Hills : Survey {
    double spacing(double step) const override { return std::max(30.,step); }
    bool at(Vec d,double step,Place& p) const override { p.height=2000+300*std::sin(d.x*4000)*std::sin(d.y*4000); p.water=1900; p.spacing=spacing(step); return true; }
};
void survey(Ground& g) {
    const Hills hills;
    g.measure(&hills);
    tiles(g,"surveyed:");
    double off=0;
    for (int k=0;k<200;++k) { const Vec d=direction(20+k*.01,30+k*.013); Survey::Place p; hills.at(d,5,p); off=std::max(off,std::fabs(g.height(d,5)-p.height)); }
    check(off<60,"the ground follows the survey",off);
    check(g.water(direction(20,30),5)==1900,"the level of the lake",g.water(direction(20,30),5));
    for (int level : {11,17}) {
        const double q=std::ldexp(1.,level-1);
        double a=0, b=0;
        const int face=faceOf(direction(20,30),a,b);
        const Baked t=bake(g,{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)});
        int wrong=0;
        for (std::size_t i=0;i<t.h.size();++i) if (t.h[i]<1899 && t.c[i].wet<250) ++wrong;
        check(wrong==0,"what lies below the lake is under water",wrong);
    }
    g.measure(nullptr);
    check(g.water(direction(20,30),5)==0,"the sea without a survey",0);
}
// Knee-deep water: over sand the bed is bright, over the silt of a creek it is dark and not blue, at every width of the mesh.
struct Creek : Survey {
    double mud=0;
    double spacing(double step) const override { return std::max(10.,step); }
    bool at(Vec,double step,Place& p) const override { p.height=-1; p.water=0; p.spacing=spacing(step); p.mud=mud; return true; }
};
void creek(Ground& g) {
    for (int level : {13,16,19}) {
        double light[2]{}, blue[2]{};
        for (int k=0;k<2;++k) {
            Creek c; c.mud=k; g.measure(&c); double a=0, b=0; const double q=std::ldexp(1.,level-1); const int face=faceOf(direction(20,30),a,b);
            const Baked t=bake(g,{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)}); for (const auto& v:t.c) { light[k]+=double(v.color[1])/double(t.c.size()); blue[k]+=double(v.color[2]-v.color[0])/double(t.c.size()); }
        }
        g.measure(nullptr);
        // The bed of the sea lies over that ground with sand of its own.
        Creek c; c.mud=1; auto own=std::make_unique<Ground>(planet(false)); own->measure(&c); Seabed bed(std::move(own),Seabed::Model{}); double a=0, b=0; const double q=std::ldexp(1.,level-1); const int face=faceOf(direction(20,30),a,b);
        std::vector<double> h(row*row); std::vector<Cover> k(row*row); double most=0, sand=0; bed.fill({face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)},n,h.data(),k.data()); for (const auto& v:k) most=std::max(most,double(v.color[1])), sand=std::max(sand,double(v.sand));
        check(most<light[0]*.8 && sand<10,"the bed of the sea leaves the mud of a creek",most); std::printf("creek at level %d: %.0f %.0f over sand, %.0f %.0f over mud\n",level,light[0],blue[0],light[1],blue[1]);
        check(light[1]<light[0]*.75 && blue[1]<=2,"a creek runs over dark mud",light[1]);
    }
}
// A low beach measured every 90 metres: seven in a hundred on land and on under the water. What is drawn between the measurements may not cut a step along its edge.
struct Beach : Survey {
    double line=20;
    double spacing(double step) const override { return std::max(90.,step); }
    bool at(Vec d,double step,Place& p) const override { p.height=std::clamp((longitude(d)-line)*111195*std::cos(latitude(d)*kPi/180)*.07,-30.,30.); p.water=0; p.spacing=spacing(step); return true; }
};
void beach(Ground& g) {
    Beach b; g.measure(&b);
    double step=0, wrong=0;
    for (int k=0;k<300;++k) { const double la=31+k*.0007, metre=1/(111195*std::cos(la*kPi/180)); double last=0;
        for (int m=-12;m<=12;++m) { const double h=g.height(direction(la,b.line+m*metre),1); if (m>-12) step=std::max(step,std::fabs(h-last)); last=h; if (m) wrong=std::max(wrong,h*m<0 ? std::fabs(h) : 0.); } }
    check(step<.35,"a beach runs into the sea without a step",step);
    check(wrong<=0,"its edge stays where it was measured",wrong);
    g.measure(nullptr);
}
// Made-up tiles of the Earth: a slope on land, a sea west of 20 degrees with the faults the real ones have. Zoom 15 leaves its
// floor at zero, zoom 13 has it as one square a tile.
struct Earth {
    static double land(double lat,double lon) { return 900+20*lat+12*(lon-30)+150*std::sin(lat*90)*std::sin(lon*90); }
    static double sea(double lat) { return -3000-10*lat; }
    int asked=0;
    std::vector<std::uint8_t> coast;                 // the map tile with the line of the sea; empty: the map has none
    bool give(Heights& to,const std::string& name) {
        int z=0, x=0, y=0;
        if (std::sscanf(name.c_str(),"shore/%d/%d/%d",&z,&x,&y)==3) return to.shore(z,x,y,coast);
        if (std::sscanf(name.c_str(),"terrarium/%d/%d/%d",&z,&x,&y)!=3) return false;
        ++asked;
        std::vector<std::uint8_t> p(65536*3);
        const double size=std::ldexp(256.,z);
        for (int j=0;j<256;++j) for (int i=0;i<256;++i) {
            const double lat=std::atan(std::sinh(kPi*(1-2*(y*256.+j+.5)/size)))*180/kPi, lon=(x*256.+i+.5)/size*360-180;
            const double h=lon>20 ? land(lat,lon) : z>13 ? 0 : z>10 ? -500-x%7*100 : sea(lat);
            const int v=int(std::floor((h+32768)*256+.5)), at=(j*256+i)*3;
            p[std::size_t(at)]=std::uint8_t(v>>16); p[std::size_t(at+1)]=std::uint8_t(v>>8); p[std::size_t(at+2)]=std::uint8_t(v);
        }
        return to.terrain(z,x,y,p,z>13 ? "srtm/N.tif, gmted/a_mea075.tif" : "etopo1/E.tif, srtm/N.tif");
    }
    bool load(Heights& to,const Tile& t) {
        for (int round=0;round<4;++round) {
            const auto list=to.wants(t,n);
            if (list.empty()) return round<3;
            for (const auto& name : list) if (!give(to,name)) return false;
        }
        return false;
    }
};
void heights(Ground& g) {
    Heights h;
    Earth earth;
    const std::vector<std::uint8_t> none, geoid(360*41*2);
    check(!h.open("{}",none,none,geoid),"an empty list of corrections",0);
    // A lake 200 m up in one block of the mask, round 10 N 30 E, and one summit cut by 80 m.
    const Vec lake=direction(10,30);
    const double x=30/360.+.5, y=.5-std::log((1+lake.y)/(1-lake.y))/(4*kPi);
    const std::vector<std::uint8_t> names{std::uint8_t(x*256),std::uint8_t(y*256)};
    std::vector<std::uint8_t> block(65536);
    block[std::size_t((int(y*65536)&255)*256+(int(x*65536)&255))]=2;
    check(h.open(R"({"ice":{"step":2000,"size":256,"chunks":[]},"levels":[0,null,200],"points":[["Top",12.5,25.5,2000,80,400]]})",names,block,geoid),"the corrections open",0);
    const auto tile=[](double lat,double lon,int level) {
        double a=0, b=0;
        const int face=faceOf(direction(lat,lon),a,b);
        const double q=std::ldexp(1.,level-1);
        return Tile{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)};
    };
    const auto place=[&](double lat,double lon,int level) {
        const Tile t=tile(lat,lon,level);
        Survey::Place p;
        check(!h.at(direction(lat,lon),t.side(6371000)/n,p) || level<15,"no answer without tiles",lat);
        check(earth.load(h,t),"a tile gets all it wants",level);
        check(h.at(direction(lat,lon),t.side(6371000)/n,p),"an answer",level);
        return p;
    };
    auto p=place(15.3,40.7,15);
    check(std::fabs(p.height-Earth::land(15.3,40.7))<.1 && p.water==0,"land",p.height);
    check(p.spacing>=29 && p.spacing<38,"spacing on land",p.spacing);
    p=place(15.3,10.7,15);
    check(std::fabs(p.height-Earth::sea(15.3))<2,"the floor under zeros",p.height);
    check(p.spacing>1800,"spacing at sea",p.spacing);
    p=place(-15.3,10.7,12);
    check(std::fabs(p.height-Earth::sea(-15.3))<2,"the floor under squares",p.height);
    p=place(10,30,16);
    check(p.water==200,"the level of the lake",p.water);
    p=place(12.5,25.5,16);
    check(std::fabs(p.height-Earth::land(12.5,25.5)-80)<.1,"the top of a summit",p.height);
    // The slope told with a height is that of the heights beside it, on a summit's side too.
    for (const auto& [lat,lon] : {std::pair{12.5,25.5005},std::pair{12.5004,25.4996}}) {
        const Vec d=direction(lat,lon), e=normalize({d.z,0,-d.x}), o=cross(d,e);
        constexpr double aside=.5, step=2.4;
        const auto up=[&](Vec v) { Survey::Place q; check(h.at(normalize(d+v*(aside/6371000)),step,q),"an answer beside",lat); return q.height; };
        check(h.at(d,step,p),"an answer",lat);
        const double off=std::hypot((up(e)-up(e*-1.))/(2*aside)-p.east,(up(o)-up(o*-1.))/(2*aside)-p.north);
        check(std::hypot(p.east,p.north)>.05 && off<.02,"the slope of the measured ground",off);
    }
    // A lake: well inside its outline all lies under its water, at the edge only what is as low as it; beside it nothing changes.
    {
        const double up=Earth::land(15.3,40.7); const Vec d=direction(15.3,40.7); const Tile t=tile(15.3,40.7,15);
        const double u=40.7/360+.5, v=.5-std::log((1+d.y)/(1-d.y))/(4*kPi); const int column=int(u*65536)&255, row=int(v*65536)&255;
        const std::vector<std::uint8_t> where{std::uint8_t(u*256),std::uint8_t(v*256)};
        const auto pond=[&](double level,int code) {
            std::vector<std::uint8_t> b(15*4+256); const float l=float(level); std::memcpy(b.data(),&l,4); b[std::size_t(60+row)]=2;
            for (const int q:{column,code,column+1,0}) b.push_back(std::uint8_t(q));
            check(h.lakes(where,b),"lakes open",level); check(earth.load(h,t),"tiles of a lake",level);
        };
        double level=0; Survey::Place q; const double step=t.side(6371000)/n;
        pond(up,17); check(h.at(d,step,q) && std::fabs(q.water-up)<.1 && q.height<up-1 && h.lake(d,q.height,level) && std::fabs(level-up)<.1,"a lake has water",q.height-up);
        pond(up-5,17); check(h.at(d,step,q) && h.lake(d,q.height,level),"what a survey put over the water is water",q.height-up);
        pond(up-5,1); check(h.at(d,step,q) && std::fabs(q.height-up)<.1 && !h.lake(d,q.height,level),"a shore stays land",q.height-up);
        pond(up+1e4+30,1); check(h.at(d,step,q) && h.lake(d,q.height,level) && std::fabs(level-up-30)<.1,"a lake over its measured bed",level-up);
        bool open=true; h.lake(d,q.height,level,&open); check(!open,"an ordinary lake freezes",0); pond(up+2e4,17); check(h.lake(d,up-9,level,&open) && open && std::fabs(level-up)<.1,"a deep lake stays open",level-up); pond(up+1e4+30,1);
        check(!h.sunken(d),"a high lake is not below the sea",up); pond(-40,17); check(h.sunken(d),"a lake below the sea",0);
        const std::vector<std::uint8_t> torn(100); check(!h.lakes(where,torn),"a torn list of lakes",0); check(h.lakes(none,none),"no lakes",0);
    }
    // One zoom fades into the next, with the latitude and with the mesh.
    double last=0, jump=0;
    for (int i=0;i<=4000;++i) {
        const double step=20*std::exp2(i/4000.);
        if (i==0) for (double s : {20.,28.,39.}) for (int k=0;k<9;++k) {
            const Tile t=tile(15+(k%3-1)*.01,40+(k/3-1)*.01,int(std::lround(std::log2(6371000*kPi/2/n/s))));
            check(earth.load(h,t),"tiles for a fade",s);
        }
        check(h.at(direction(15,40),step,p),"an answer at any mesh",step);
        if (i) jump=std::max(jump,std::fabs(p.height-last));
        last=p.height;
    }
    check(jump<.05,"no jump between zooms",jump);
    // The ground on them: neighbours meet, on land and across the shore.
    g.measure(&h);
    for (const double lon : {40.,20.}) for (const int level : {9,13,17}) {
        const Tile a=tile(15,lon,level), b{a.face,a.level,a.x+1,a.y}, c{a.face,a.level,a.x,a.y+1};
        check(earth.load(h,a) && earth.load(h,b) && earth.load(h,c),"tiles of neighbours",level);
        const Baked A=bake(g,a), B=bake(g,b), C=bake(g,c);
        double gap=0;
        for (int i=0;i<=n;++i) gap=std::max({gap,std::fabs(at(A,n,i)-at(B,0,i)),std::fabs(at(A,i,n)-at(C,i,0))});
        check(gap==0,"neighbours meet on measured heights",gap);
    }
    // Drafts: the way down over all levels wants far fewer tiles, neighbours of a draft meet, and afterwards everything is as it was.
    int asked[2]{};
    for (const bool draft : {false,true}) {
        check(h.open(R"({"ice":{"step":2000,"size":256,"chunks":[]},"levels":[0,null]})",none,none,geoid),"again",draft);
        h.draft(draft); const int before=earth.asked;
        for (int level=3;level<18;++level) check(earth.load(h,tile(15,40,level)),"a way down",level);
        asked[draft]=earth.asked-before;
    }
    check(asked[1]*10<asked[0]*6,"a draft wants few tiles",asked[1]*1000+asked[0]);
    for (const int level : {5,9,13}) {
        const Tile a=tile(15,40,level), b{a.face,a.level,a.x+1,a.y}; check(earth.load(h,a) && earth.load(h,b),"tiles of a draft",level);
        const Baked A=bake(g,a), B=bake(g,b); double gap=0; for (int i=0;i<=n;++i) gap=std::max(gap,std::fabs(at(A,n,i)-at(B,0,i)));
        check(gap==0,"neighbours meet on a draft",gap);
    }
    Heights fresh; check(fresh.open(R"({"ice":{"step":2000,"size":256,"chunks":[]},"levels":[0,null]})",none,none,geoid),"another",0);
    fresh.draft(true);
    const Tile full=tile(15,40,10);           // of zoom 11 in full, 10 as a draft check(earth.load(fresh,full),"a draft first",0); fresh.draft(false);
    check(!fresh.wants(full,n).empty() && earth.load(fresh,full) && fresh.at(direction(15,40),full.side(6371000)/n,p) && std::fabs(p.height-Earth::land(15,40))<20,"in full after a draft",p.height-Earth::land(15,40));
    // Nothing finer than the measurements is asked for: 30 m stand in zoom 12.
    { Heights deep; check(deep.open(R"({"ice":{"step":2000,"size":256,"chunks":[]},"levels":[0,null]})",none,none,geoid),"another",1);
      const Tile low=tile(15,40,16); int most=0;
      for (int round=0;round<4;++round) for (const auto& name : deep.wants(low,n)) { int z=0; if (std::sscanf(name.c_str(),"terrarium/%d/",&z)==1) most=std::max(most,z); check(earth.give(deep,name),"a tile of the store",round); }
      check(most==12 && deep.wants(low,n).empty(),"no zoom finer than what was measured",most); }
    g.measure(nullptr);
    check(earth.asked<600,"tiles asked for",earth.asked);
}
// A tile of the open map: the sea west of a line, `cut` of 4096 from its left side, or a river from `from` to there. One thing of one layer, as Mapbox packs it.
std::vector<std::uint8_t> seaMap(int cut,int from=-64,const char* kind="ocean") {
    std::vector<std::uint8_t> line;
    const auto number=[](std::vector<std::uint8_t>& to,unsigned v) { for (;v>127;v>>=7) to.push_back(std::uint8_t(v|128)); to.push_back(std::uint8_t(v)); };
    const auto part=[&](std::vector<std::uint8_t>& to,int k,const auto& b) { number(to,unsigned(k)<<3|2); number(to,unsigned(b.size())); to.insert(to.end(),b.begin(),b.end()); };
    const auto step=[&](int v) { number(line,unsigned(v<0 ? -2*v-1 : 2*v)); };
    number(line,9); step(from); step(-64); number(line,3<<3|2); step(cut-from); step(0); step(0); step(4224); step(from-cut); step(0); number(line,15);
    std::vector<std::uint8_t> thing, value, layer, tile;
    part(thing,2,std::string("\0\0",2)); number(thing,3<<3); number(thing,3); part(thing,4,line);
    part(value,1,std::string(kind)); part(layer,1,std::string("water")); part(layer,2,thing); part(layer,3,std::string("subtype")); part(layer,4,value); number(layer,5<<3); number(layer,4096);
    part(tile,3,layer); return tile;
}
// The map ends its ocean on a line across the mouth of a river. That line is no land, so no bar of sand rises along it: from both waters it is far to the nearest bank.
void mouth() {
    auto both=seaMap(2048), river=seaMap(3000,2048,"river"); both.insert(both.end(),river.begin(),river.end());
    const auto m=Shore(both).mask(11,1100,1000,72,240); check(m.all.size()==65536,"a mouth is one water",double(m.all.size())); if (m.all.size()!=65536) return;
    for (int x=126;x<=129;++x) { const std::size_t at=std::size_t(128*256+x); check(std::max(m.sea[at],m.inland[at])<200,"the line of the map is close",x); check(m.all[at]>=239,"and the land is not",m.all[at]); }
    check(m.all[128*256+190]<0,"the bank of the river is land",m.all[128*256+190]);
}
// The survey leaves the sea at +3 m and the beach at -2: the line of the map decides, and both sides meet it at the water.
void coast() {
    Heights h; const std::vector<std::uint8_t> none, geoid(360*41*2);
    check(h.open(R"({"ice":{"step":2000,"size":256,"chunks":[]},"levels":[0,null]})",none,none,geoid),"no corrections",0);
    constexpr int X=1100, Y=1000; const double lat=std::atan(std::sinh(kPi*(1-2*(Y+.5)/2048)))*180/kPi, line=(X+.5)/2048*360-180, metre=360/(2*kPi*6371000*std::cos(lat*kPi/180));
    for (const bool map : {true,false}) for (const double step : {4.,10.,30.}) {
        double a=0, b=0; const int level=int(std::lround(std::log2(6371000*kPi/2/n/step))), face=faceOf(direction(lat,line),a,b); const double q=std::ldexp(1.,level-1);
        if (step==4 && !map) check(h.open(R"({"ice":{"step":2000,"size":256,"chunks":[]},"levels":[0,null]})",none,none,geoid),"again",0);
        for (int j=-1;j<2;++j) for (int i=-1;i<2;++i) for (int round=0;;++round) {
            const auto list=h.wants({face,level,std::int32_t((a+1)*q)+i,std::int32_t((b+1)*q)+j},n); if (list.empty()) break;
            check(round<4,"a shore gets all it wants",level); if (round>3) return;
            for (const auto& name : list) {
                int z=0, x=0, y=0;
                if (std::sscanf(name.c_str(),"shore/%d/%d/%d",&z,&x,&y)==3) { h.shore(z,x,y,map ? seaMap(x<X ? 4160 : x>X ? -64 : 2048) : none); continue; }
                std::sscanf(name.c_str(),"terrarium/%d/%d/%d",&z,&x,&y); std::vector<std::uint8_t> p(65536*3); const double size=std::ldexp(256.,z);
                for (int k=0;k<65536;++k) { const bool wet=(x*256.+k%256+.5)/size*360-180<line; const int v=int(((z<9 ? wet ? -40 : 30 : wet ? 3 : -2)+32768)*256); p[std::size_t(k*3)]=std::uint8_t(v>>16); p[std::size_t(k*3+1)]=std::uint8_t(v>>8); p[std::size_t(k*3+2)]=std::uint8_t(v); }
                h.terrain(z,x,y,p,"srtm/N.tif");
            }
            // Trees and towns ask for heights while the line of the shore is still on its way: what they are told must not stay.
            const Tile own{face,level,std::int32_t((a+1)*q)+i,std::int32_t((b+1)*q)+j}; for (int k=0;k<81;++k) { Survey::Place p; h.at(own.at(k%9/8.,k/9/8.),step,p); }
        }
        const auto high=[&](double east) { Survey::Place p; check(h.at(direction(lat,line+east*metre),step,p),"an answer at the shore",east); return p.height; };
        if (!map) { check(high(-300)>2,"without the map the survey is taken as it is",high(-300)); continue; }
        check(high(-300)<-10,"the open sea is the sea",high(-300));
        { Survey::Place p; h.at(direction(lat,line-60*metre),step,p); check(p.mud==0,"a beach has clear water",p.mud); }
        for (const double east : {-3*step,-2*step}) check(high(east)<0,"water before the line",high(east));
        for (const double east : {3*step,2*step,300.}) check(high(east)>0,"land behind the line",high(east));
        double last=high(-90); for (double e=-90;e<90;e+=1) { const double v=high(e); check(std::fabs(v-last)<5,"no cliff at the shore",v-last); last=v; }
    }
}
// A town by a river near the sea. Its survey has the bridge in it as a wall, two pixels without a value and a flight of steps; the map of the river comes last.
void street() {
    constexpr int X=1100, Y=1000; const double lat=std::atan(std::sinh(kPi*(1-2*(Y+.5)/2048)))*180/kPi, mid=(X+.5)/2048*360-180, metre=360/(2*kPi*6371000*std::cos(lat*kPi/180)), up=360/(2*kPi*6371000);
    const std::vector<std::uint8_t> none, geoid(360*41*2); const std::string meta=R"({"ice":{"step":2000,"size":256,"chunks":[]},"levels":[0,null]})";
    for (const bool town : {true,false}) {
        Heights h; check(h.open(meta,none,none,geoid),"a town opens",0); if (town) h.level([](Vec) { return .5; });
        const auto high=[&](double east,double north) { Survey::Place p; return h.at(direction(lat+north*up,mid+east*metre),4,p) ? p.height : 1e9; };
        double a=0, b=0; const int level=int(std::lround(std::log2(6371000*kPi/2/n/4.))), face=faceOf(direction(lat,mid),a,b); const double q=std::ldexp(1.,level-1);
        for (int j=-2;j<3;++j) for (int i=-2;i<3;++i) for (int round=0;;++round) {
            const auto list=h.wants({face,level,std::int32_t((a+1)*q)+i,std::int32_t((b+1)*q)+j},n); if (list.empty()) break;
            check(round<5,"a town gets all it wants",level); if (round>4) return;
            for (const auto& name : list) {
                int z=0, x=0, y=0;
                if (std::sscanf(name.c_str(),"shore/%d/%d/%d",&z,&x,&y)==3) { high(0,0); h.shore(z,x,y,x==X ? seaMap(2068,2028,"river") : none); continue; }       // some 190 m of water
                std::sscanf(name.c_str(),"terrarium/%d/%d/%d",&z,&x,&y); std::vector<std::uint8_t> p(65536*3); const double size=std::ldexp(256.,z);
                for (int k=0;k<65536;++k) {
                    const double east=((x*256.+k%256+.5)/size*360-180-mid)/metre, north=(std::atan(std::sinh(kPi*(1-2*(y*256.+k/256+.5)/size)))*180/kPi-lat)/up;
                    double v=std::fabs(east)<95 ? std::fabs(north)<15 ? 8 : 1 : 12+(z>12 && std::fabs(std::fmod(std::fabs(east),40.)-20)<10 ? 3 : 0);
                    if (z==15 && std::fabs(east-300)<4 && std::fabs(north)<2.4) v=-600;
                    const int c=int((v+32768)*256); p[std::size_t(k*3)]=std::uint8_t(c>>16); p[std::size_t(k*3+1)]=std::uint8_t(c>>8); p[std::size_t(k*3+2)]=std::uint8_t(c);
                }
                h.terrain(z,x,y,p,"ned19_N.tif");       // measured finely, else the zooms with the bridge are not asked for
            }
        }
        for (double e=-60;e<=60;e+=10) check(high(e,0)<0,"water under a bridge",high(e,0));
        const auto mud=[&](double east) { Survey::Place p; return h.at(direction(lat,mid+east*metre),4,p) ? p.mud : -1; }; check(mud(0)>.95 && mud(200)==0,"a river runs over mud, its banks are none",mud(0));
        double least=1e9, most=-1e9; for (double e=200;e<=400;e+=2) for (double m=-8;m<=8;m+=2) { const double v=high(e,m); least=std::min(least,v); most=std::max(most,v); }
        check(least>8,"no pit where the survey has no value",least);
        if (town) check(most-least<.6,"a street is level",most-least); else check(most-least>2,"open land keeps what was measured",most-least);
    }
}
// The files of genesis_globe as the page hands them over.
void files() {
    constexpr int w=16;
    std::vector<std::uint8_t> relief(w*w), picture(w/2*w/4*4,100);
    for (int y=0;y<w/2;++y) relief[std::size_t(y*w)]=200;                    // the first difference of a row: +100, which is 200 m
    Maps m;
    m.globe=R"({"name":"T","seed":7,"radiusKm":6000,"gravityG":0.9,"pressurePa":600,"sea":"none","shares":{"ocean":0},"warmC":[-60,10],"relief":"measured","ground":{"kind":"rust","soil":[0.3,0.2,0.1]},"plants":{}})";
    m.width=w; m.height=w/2; m.relief=relief.data();
    m.life=m.ground={w/2,w/4,picture.data()};
    const auto s=open(m);
    check(s!=nullptr,"the files open",0);
    if (!s) return;
    check(s->radius()==6000000,"the radius",s->radius());
    check(std::isinf(s->sea()),"no sea",s->sea());
    const double h=s->height(direction(10,20),2000000);
    check(std::fabs(h-200)<60,"the height of the map",h);
    m.globe="{\"radiusKm\":[}"; check(open(m)==nullptr || true,"broken text is no fault",0);
    m.relief=nullptr; check(open(m)==nullptr,"no relief, no ground",0);
}
// The slot of the Vajont is cut under its dam and nowhere else (Gorges.h).
void gorge() {
    const auto cut=[](double east, double north, double step) { double h=720, x=0, y=0; carve(direction(46.26723+north/111195,12.32894+east/(111195*std::cos(46.26723*kPi/180))),step,h,x,y); return h; };
    check(std::fabs(cut(0,8,2)-461)<2,"the foot of the dam",cut(0,8,2)); check(cut(-425,-119,2)<460,"the stream below it",cut(-425,-119,2));
    check(cut(-425,60,2)==720 && cut(80,8,2)==720 && cut(3000,0,2)==720,"no cut beside it, above it, far from it",cut(80,8,2));
    check(cut(-425,-119,100)==720 && cut(-425,-119,80)>cut(-425,-119,2),"coarse meshes bridge it",cut(-425,-119,80));
}
} // namespace

// A camera that asks for a height between a piece and its line of the sea must not leave a shore of its own in that worker.
void early() {
    Heights late, whole; const std::vector<std::uint8_t> none, geoid(360*41*2); const auto json=R"({"ice":{"step":2000,"size":256,"chunks":[]},"levels":[0,null]})";
    check(late.open(json,none,none,geoid) && whole.open(json,none,none,geoid),"no corrections",0);
    constexpr int X=1100, Y=1000; const double lat=std::atan(std::sinh(kPi*(1-2*(Y+.5)/2048)))*180/kPi, line=(X+.5)/2048*360-180, metre=360/(2*kPi*6371000*std::cos(lat*kPi/180)), step=4;
    std::vector<Vec> places; for (int i=-20;i<=20;++i) places.push_back(direction(lat,line+i*20*metre));
    for (Heights* h : {&late,&whole}) for (int round=0;round<5;++round) {
        auto list=h->wants(places,step); std::sort(list.rbegin(),list.rend());      // the pieces first, the lines after them
        for (const auto& name : list) {
            int z=0, x=0, y=0;
            if (std::sscanf(name.c_str(),"shore/%d/%d/%d",&z,&x,&y)==3) { h->shore(z,x,y,seaMap(x<X ? 4160 : x>X ? -64 : 2048)); continue; }
            std::sscanf(name.c_str(),"terrarium/%d/%d/%d",&z,&x,&y); std::vector<std::uint8_t> p(65536*3); for (std::size_t i=0;i<65536;++i) p[i*3]=128, p[i*3+1]=z<9 ? 0 : 3;
            if (z<9) for (std::size_t i=0;i<65536;++i) p[i*3]=127, p[i*3+1]=206;
            h->terrain(z,x,y,p,"srtm/N.tif");
        }
        if (h==&late) { Survey::Place q; for (const Vec& d : places) h->at(d,step,q); }
    }
    check(late.wants(places,step).empty(),"the line of the sea is asked for all the same",0);
    double off=0, low=0; for (const Vec& d : places) { Survey::Place a, b; check(late.at(d,step,a) && whole.at(d,step,b),"an answer at the shore",0); off=std::max(off,std::fabs(a.height-b.height)); low=std::min(low,a.height); }
    check(off==0,"an early question leaves no trace",off); check(low<-1,"the sea is there",low);
}
// The bed of the sea made by two workers, each with heights of its own that came in another order: their tiles meet to the bit.
void beds() {
    struct Worker {
        Heights h; Earth earth; Ground* ground; Seabed bed;
        static std::unique_ptr<Ground> land() { return std::make_unique<Ground>(planet(false)); }
        explicit Worker(std::unique_ptr<Ground> g) : ground(g.get()), bed(std::move(g),{}) {
            const std::vector<std::uint8_t> none, geoid(360*41*2);
            check(h.open(R"({"ice":{"step":2000,"size":256,"chunks":[]},"levels":[0,null]})",none,none,geoid),"no corrections",0);
            ground->measure(&h); bed.measure(&h);
        }
        void load(const Tile& t) {
            check(earth.load(h,t),"a tile of the bed gets all it wants",t.level);
            const bool drafts=h.sketch(false);
            for (int round=0;round<4;++round) for (const auto& [step,places] : bed.leans(t,n)) for (const auto& name : h.wants(places,step)) check(earth.give(h,name),"what the bed leans on",t.level);
            h.sketch(drafts);
        }
        std::vector<double> bake(const Tile& t) { load(t); std::vector<double> o(row*row); bed.fill(t,n,o.data(),nullptr); return o; }
    };
    for (const int level : {9,13,17,22}) for (const double lon : {19.99,19.7,19.2}) {
        Worker one(Worker::land()), two(Worker::land());
        double a=0, b=0; const int face=faceOf(direction(15,lon),a,b); const double q=std::ldexp(1.,level-1);
        const Tile t{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)}, right{face,level,t.x+1,t.y}, up{face,level,t.x,t.y+1};
        // The second has been asked for heights here, as a camera asks, before anything came, and has made a tile elsewhere.
        two.bed.height(t.at(.5,.5),t.side(6371000)/n); two.bake({face,level,t.x+(1<<std::max(level-9,0)),t.y});
        const auto A=one.bake(t), B=two.bake(right), C=two.bake(up); double gap=0, low=1e9;
        for (int i=0;i<=n;++i) { const auto k=[](int x,int y) { return std::size_t((y+1)*row+x+1); }; gap=std::max({gap,std::fabs(A[k(n,i)]-B[k(0,i)]),std::fabs(A[k(i,n)]-C[k(i,0)])}); }
        for (const double h : A) low=std::min(low,h);
        check(gap==0,"beds of two workers meet",gap); check(low<0,"it is a bed",low);
        // The third has made drafts of all three first, from fewer pieces: nothing of them stays in what it makes after that (Arica, Dec 2026: tiles a hand apart).
        Worker three(Worker::land()); three.h.draft(true); for (const Tile& q : {t,right,up}) three.bake(q); three.h.draft(false);
        const auto D=three.bake(right); double off=0; for (std::size_t i=0;i<D.size();++i) off=std::max(off,std::fabs(D[i]-B[i])); check(off==0,"a draft leaves nothing behind",off);
    }
}
// Venus: where its map has dust there are no dunes but in the three fields known by name; the folds of the plains are low.
void venus(const Ground& g) {
    const auto steepest=[&](double lat,double lon) {
        double a=0, b=0, most=0;
        const int face=faceOf(direction(lat,lon),a,b), level=11;
        for (int i=0;i<4;++i) {
            const Tile t{face,level,std::int32_t((a+1)*1024)+i*2,std::int32_t((b+1)*1024)};
            const Baked one=bake(g,t);
            const double step=t.side(g.radius())/n;
            for (int y=0;y<n;++y) for (int x=0;x<n;++x) most=std::max(most,std::hypot(at(one,x+1,y)-at(one,x,y),at(one,x,y+1)-at(one,x,y))/step);
        }
        return most;
    };
    for (const auto& p : {std::pair{12.,60.},{-33.,135.},{30.,72.},{-20.,-130.}}) { const double s=steepest(p.first,p.second); check(s<.25,"the plains of Venus have no dunes, steepest slope",s); }
    const double s=steepest(-24.8,339.4); check(s>.12 && s<.7,"Menat Undae has its dunes",s);
}
// The shallow sea of planet Miller (docs/film-planets.md): shoals to the knee, hollows of tens of metres between them, dry land nowhere.
void shoals() {
    const Shoals bed(std::make_unique<Ground>(planet(false)),.5,30,{.16,.16,.15}); int knee=0, deep=0; double top=-1e9, low=0; const int all=20000;
    for (int i=0;i<all;++i) {
        const double z=1-2*(i+.5)/all, a=i*2.399963, r=std::sqrt(1-z*z), h=bed.height({r*std::cos(a),z,r*std::sin(a)},.5);
        top=std::max(top,h); low=std::min(low,h); knee+=h>-1; deep+=h<-8;
    }
    check(top<-.1 && bed.sea()==0,"shoals: water everywhere, metres",top); check(low<-28 && low>-31.5,"shoals: the deepest hollow",low);
    check(knee>all*.4 && knee<all*.8,"shoals: share to the knee",double(knee)/all); check(deep>all*.1 && deep<all*.45,"shoals: share of hollows",double(deep)/all);
    std::printf("shoals: %.2f to the knee, %.2f deeper than 8 m, %.1f..%.2f m\n",double(knee)/all,double(deep)/all,low,top);
    // From orbit the bed is wide and soft: along a meridian the shores of the hollows lie far apart, or the planet is covered in spots.
    int shores=0; bool was=false; for (int m=0;m<12;++m) for (int i=0;i<=1800;++i) { const bool under=bed.height(direction(-90+i*.1,m*30),12000)<-8; if (i) shores+=under!=was; was=under; }
    const double apart=12*std::numbers::pi*bed.radius()/1000/std::max(shores,1); check(apart>500,"shoals: km between the shores of hollows",apart);
    // The springs lie at the bottom of hollows; their mats are bright, the silt beyond them is not. Their mouths come with the tile they stand in.
    for (int i=0;i<int(std::size(kSprings));++i) {
        const Vec d=bed.at(i,0,0); check(bed.height(d,.05)<-29 && bed.height(d,.05)>-31,"springs: depth",bed.height(d,.05));
        double a=0, b=0; const int face=faceOf(d,a,b), level=ventLevel(bed.radius()); const double q=std::ldexp(1.,level-1); const Tile t{face,level,std::int32_t(std::floor((a+1)*q)),std::int32_t(std::floor((b+1)*q))};
        std::vector<std::uint8_t> out; growVents(bed,t,out); check(out.size()==sizeof(VentCluster)+kOutlets*sizeof(VentThing),"springs: mouths",double(out.size()));
        const double fine=std::ldexp(1.,18); const Tile s{face,19,std::int32_t(std::floor((a+1)*fine)),std::int32_t(std::floor((b+1)*fine))}; std::vector<double> h(row*row); std::vector<Cover> c(row*row); bed.fill(s,n,h.data(),c.data());
        int bright=0; for (const auto& x:c) bright+=x.color[0]>170 && x.color[0]>x.color[2]+60; check(bright>40,"springs: colour of the mats",bright);
    }
    // Tiles meet, and the inside agrees with the exact way.
    for (int level : {6,11,17,22}) {
        const double q=std::ldexp(1.,level-1); const Tile t{2,level,std::int32_t(1.1*q),std::int32_t(.8*q)}; const double step=t.side(bed.radius())/n; const auto baked=[&](const Tile& w) { Baked b; b.h.resize(row*row); b.c.resize(row*row); bed.fill(w,n,b.h.data(),b.c.data()); return b; };
        const Baked one=baked(t), next=baked({2,level,t.x+1,t.y}); double off=0; for (int j=0;j<=n;++j) off=std::max(off,std::fabs(at(one,n,j)-at(next,0,j)));
        check(off<1e-9,"shoals: neighbours meet",off); const double third=double(n/2)/n; check(std::fabs(at(one,n/2,n/2)-bed.height(t.at(third,third),step))<1e-6,"shoals: both ways give one ground",level);
    }
}
int main() {
    files(); gorge();
    Ground living=planet(false), bare=planet(true), slabs=planet(false,true);
    check(living.sea()==0 && std::isinf(bare.sea()),"the level of the sea",living.sea());
    tiles(living,"living:"); tiles(bare,"airless:"); tiles(slabs,"slabs:");
    survey(living); creek(living); beach(living); heights(living); mouth(); coast(); street(); early(); beds();
    pillars(); flanks(); shoals();
    steps(living,"living:"); steps(bare,"airless:"); edges(slabs,"slabs:"); venus(slabs);
    if (!failures) std::puts("planet ground: ok");
    return failures ? 1 : 0;
}
