// The ice of planets for the viewer on AIVERSE (examples/planet): icebergs are closed bodies that float upright, their parts
// fit together, the same place always holds the same ice, and floats inside a tile agree with doubles at its edge.
#include "../examples/planet/Ice.h"
#include "../examples/planet/Bergways.h"
#include "../examples/planet/Iceberg.h"
#include "../examples/planet/Ground.h"
#include "../examples/world/Keel.h"
#include <cstdio>
#include <cstring>
#include <map>
#include <set>

using namespace genesis::planet;
namespace {
int failures=0;
void check(bool ok,const char* what,double value) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr,"FAILED %s: %g\n",what,value);
}
void bergs() {
    for (int kind=0;kind<kBergs;++kind) for (const std::uint32_t seed : {3u,77u,901u}) {
        const double length=Berg(kind)==Berg::Bit ? 8 : 120;
        const IcebergShape berg(Berg(kind),seed,length);
        check(berg.steady()>0,"it stands upright",berg.steady());
        check(berg.bottom()<0 && berg.top()>0,"it reaches over and under the water",berg.top());
        const double step=length/60;
        const auto m=meshIceberg(berg,step);
        check(m.points.size()>500,"it has a surface",double(m.points.size()));
        // Parts of different fineness stand side by side: twice as fine must not mean another surface, or a hole opens between them.
        for (double s=step;s>.03;s*=.5) { double most=0, all=0; int n=0;
            for (std::size_t i=0;i+kLanes<=m.points.size();i+=kLanes*7) {
                Vec3<Real> P; for (int l=0;l<kLanes;++l) { const auto& q=m.points[i+std::size_t(l)].place; P.x[l]=q[0]; P.y[l]=q[1]; P.z[l]=q[2]; }
                const Real a=berg.solid(P,s), b=berg.solid(P,s*.5); for (int l=0;l<kLanes;++l) { const double d=std::fabs(double(a[l])-double(b[l]))/s; most=std::max(most,d); all+=d; ++n; } }
            check(all/n<.1 && most<2.5,"a finer mesh has the same surface, in cells",most); }
        // Closed: every edge is walked once each way. Volume from the faces, all of it and the part under water.
        std::map<std::pair<std::uint32_t,std::uint32_t>,int> edges;
        double volume=0;
        for (std::size_t i=0;i<m.index.size();i+=3) {
            const std::uint32_t t[3]={m.index[i],m.index[i+1],m.index[i+2]};
            Vec p[3];
            for (int k=0;k<3;++k) { ++edges[{t[k],t[(k+1)%3]}]; const auto& q=m.points[t[k]].place; p[k]={q[0],q[1],q[2]}; }
            volume+=dot(p[0],cross(p[1],p[2]))/6;
        }
        int open=0;
        for (const auto& [e,n] : edges) { const auto back=edges.find({e.second,e.first}); open+=back==edges.end() || back->second!=n; }
        check(open==0,"the mesh is closed",open);
        check(std::fabs(volume/berg.volume()-1)<.05,"the mesh holds the volume the berg floats by",volume/berg.volume());
        const auto again=meshIceberg(IcebergShape(Berg(kind),seed,length),step);
        bool same=again.points.size()==m.points.size() && again.index==m.index;
        for (std::size_t i=0;same && i<m.points.size();++i) for (int a=0;a<3;++a) same&=again.points[i].place[a]==m.points[i].place[a];
        check(same,"the same number gives the same berg",kind);
    }
}
void parts() {
    // Every point of the whole mesh is found in some part of the same step.
    const BergSeed seed{Berg::Pinnacle,5,90};
    const IcebergShape berg(seed.kind,seed.seed,seed.length);
    const int level=2;
    const double step=bergStep(seed.length,level);
    std::set<std::array<long,3>> have;
    const auto key=[&](double x,double y,double z) { return std::array<long,3>{std::lround(x/step*50),std::lround(y/step*50),std::lround(z/step*50)}; };
    for (int z=0;z<4;++z) for (int y=0;y<4;++y) for (int x=0;x<4;++x) {
        const auto m=meshPart(berg,{seed,level,x,y,z});
        const auto mid=[&](int i) { return -bergHalf(seed.length)+(i+.5)*kBergPart*step; };
        for (const auto& p : m.points) have.insert(key(mid(x)+double(p.place[0]),mid(y)+double(p.place[1]),mid(z)+double(p.place[2])));
    }
    int lost=0;
    const auto whole=meshIceberg(berg,step);
    for (const auto& p : whole.points) {
        const auto k=key(double(p.place[0]),double(p.place[1]),double(p.place[2]));
        bool found=false;
        for (long a=-1;a<2 && !found;++a) for (long b=-1;b<2 && !found;++b) for (long c=-1;c<2 && !found;++c) found=have.count({k[0]+a,k[1]+b,k[2]+c})>0;
        lost+=!found;
    }
    check(lost==0,"parts together are the whole berg",lost);
}
void places() {
    int many=0, all=0;
    for (int size=0;size<kBergSizes;++size) for (int x=0;x<40;++x) for (int y=0;y<40;++y) {
        const Tile cell{3,bergLevel(kBergCells[size],6371000),x+500,y+300};
        const auto a=bergAt(size,cell,7,true), b=bergAt(size,cell,7,true);
        check(a.seed.seed==b.seed.seed && a.chance==b.chance && a.up.x==b.up.x,"a cell always holds the same berg",x);
        check(a.seed.length>=kBergCells[size].least && a.seed.length<=kBergCells[size].most,"lengths keep to their cells",a.seed.length);
        many+=a.chance<kBergCells[size].share; ++all;
    }
    // What a worker is told of a part is all of it.
    for (int size=0;size<kBergSizes;++size) for (const bool shelves : {false,true}) for (int x=0;x<20;++x) {
        const auto p=bergAt(size,{1,bergLevel(kBergCells[size],6371000),x+90,77},11,shelves);
        const auto q=bergPartOf(bergTile({p.seed,15,32767,x,32767-x},size,shelves));
        check(q.berg.seed==p.seed.seed && q.berg.length==p.seed.length && q.berg.kind==p.seed.kind && q.level==15 && q.x==32767 && q.y==x && q.z==32767-x,"a part survives its way to a worker",x);
    }
    check(many>all/20 && many<all/2,"neither an empty sea nor a full one",double(many)/all);
    const auto at=[](double lat,double lon) { return bergHaunt(direction(lat,lon)); };
    check(at(50,-52).many>.4,"bergs off Newfoundland",at(50,-52).many);
    check(at(69.2,-52).great>.6,"great ones before Ilulissat",at(69.2,-52).great);
    check(at(-75.8,-47).great>.8 && at(-68,20).many>.4,"and round Antarctica",at(-75.8,-47).great);
    check(at(30,-40).many==0 && at(50,-20).many==0 && at(60,0).many==0 && at(-45,100).many==0 && at(75,40).many==0,"none in warm seas",0);
}
// Tables of kilometres: a thin sheet with an even top, some tens of metres over the water.
void tables() {
    for (const auto& [length,seed] : {std::pair{1500.,5u},{6000.,42u}}) {
        const IcebergShape berg(Berg::Tabular,seed,length);
        const auto m=meshIceberg(berg,std::min(length/100,40.));
        double high=0, low=0, deep=0; int tops=0;
        for (const auto& p : m.points) { high=std::max(high,double(p.place[1])); deep=std::min(deep,double(p.place[1])); if (p.normal[1]>.9f && p.place[1]>5) { low+=p.place[1]; ++tops; } }
        check(berg.steady()>0 && tops>500,"a table lies flat",tops);
        check(low/tops>20 && low/tops<60 && high<80,"it stands as high as a shelf ice wall",low/tops);
        check(deep<-150 && deep>-kBergTable*1.2,"and is as deep as a shelf",deep);
    }
}
// A tile near 70 N in floats against the same places in doubles.
void fields() {
    const double R=6371000;
    for (const int level : {10,15,19}) {
        double a=0, b=0;
        const int face=faceOf(direction(78,30),a,b);
        const double q=std::ldexp(1.,level-1);
        const Tile t{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)};
        const double step=t.side(R)/128;
        Lattice::Frame<Real> near;
        near.middle=t.at(.5,.5);
        for (int k=0;k<Lattice::sizes+2;++k) {
            const Vec p=Lattice::turned(k,near.middle*R)*(1/Lattice::wave(k));
            const double v[3]={p.x,p.y,p.z};
            for (std::size_t i=0;i<3;++i) { const double w=std::floor(v[i]); near.plain[std::size_t(k)].c[i]=std::uint32_t(std::int64_t(w)); near.plain[std::size_t(k)].f[i]=v[i]-w; }
        }
        near.pushed=near.plain;
        const Lattice::Frame<Exact> whole{};
        const IceKind kind{R,11,1,0};
        const IceField<Real> in(kind,near,step);
        const IceField<Exact> edge(kind,whole,step);
        int off=0, n=0;
        for (int j=0;j<=128;j+=3) for (int i=0;i<128;i+=8) {
            Vec3<Real> P, u;
            Vec3<Exact> Q, v;
            for (int l=0;l<kLanes;++l) {
                const Vec d=t.at((i+l)/128.,j/128.), p=(d-near.middle)*R;
                P.x[l]=float(p.x); P.y[l]=float(p.y); P.z[l]=float(p.z); u.x[l]=float(d.x); u.y[l]=float(d.y); u.z[l]=float(d.z);
                Q.x[l]=d.x*R; Q.y[l]=d.y*R; Q.z[l]=d.z*R; v.x[l]=d.x; v.y[l]=d.y; v.z[l]=d.z;
            }
            const auto one=in.sea(P,u,Real(.8));
            const auto two=edge.sea(Q,v,Exact(.8));
            for (int l=0;l<kLanes;++l) { ++n; off+=std::fabs(double(one.up[l])-two.up[l])>.03; check(one.up[l]>=0 && one.up[l]<6 && one.share[l]>=0 && one.share[l]<=1,"ice within its bounds",one.up[l]); }
        }
        check(off<=n/200,"floats and doubles give one ice",double(off)/n);
    }
}
// The floes of a tile are closed bodies: every edge of the mesh lies between two triangles, so there is no slit to look through from any side.
void shut(const Ground& ground,const Tile& tile) {
    using genesis::world::Keels; using genesis::world::Keel;
    std::vector<std::uint8_t> bytes; Keels::grow(ground,tile,bytes);
    Keels::Head h; const std::size_t grid=Keels::kGrid*2;
    check(bytes.size()>sizeof h+grid,"a tile with floes has a mesh",double(bytes.size()));
    std::memcpy(&h,bytes.data(),sizeof h);
    std::vector<Keel> v(h.points); std::memcpy(v.data(),bytes.data()+sizeof h+grid,v.size()*sizeof(Keel));
    std::vector<std::uint16_t> k(h.all); std::memcpy(k.data(),bytes.data()+sizeof h+grid+v.size()*sizeof(Keel),k.size()*2);
    std::map<std::array<float,3>,int> places; std::vector<int> name;
    for (const auto& q : v) name.push_back(places.emplace(std::array<float,3>{q.at[0],q.at[1],q.at[2]},int(places.size())).first->second);
    std::map<std::pair<int,int>,int> edges;
    for (std::size_t i=0;i<k.size();i+=3) for (int e=0;e<3;++e) { const int a=name[k[i+std::size_t(e)]], b=name[k[i+std::size_t((e+1)%3)]]; if (a!=b) ++edges[{std::min(a,b),std::max(a,b)}]; }
    int open=0; for (const auto& e : edges) open+=e.second%2;
    check(edges.size()>300 && open==0,"no slit in the floes of a tile",open);
}
// The lower side of the floes: under the water, over the bed, under a floe or its ledge, the same from two tiles that meet.
void keels() {
    Look look;
    look.sea=look.earth=true; look.seed=7;
    Fields maps;
    maps.width=256; maps.height.assign(256*128,-4000.f); maps.life.assign(128*64*3,0); maps.ground.assign(128*64*3,0);
    for (std::size_t i=2;i<maps.life.size();i+=3) maps.life[i]=215;
    const Ground ground(look,std::move(maps),128);
    constexpr int n=64, row=n+3;
    static float low[row*row], there[row*row], next[row*row], nextThere[row*row];
    static double high[row*row];
    int under=0, over=0, tiles=0;
    double apart=0;
    for (const int level : {16,18}) for (int k=0;k<6;++k) {
        double a=0, b=0;
        const int face=faceOf(direction(-62.36+k*.004,.07),a,b);
        const double q=std::ldexp(1.,level-1);
        const Tile t{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)}, right{face,level,t.x+1,t.y};
        if (!ground.underside(t,n,low,there)) continue;
        ++tiles;
        ground.fill(t,n,high,nullptr);
        for (int i=0;i<row*row;++i) if (there[i]>=.5f) {
            ++under; check(low[i]<=-.4f && low[i]>-40,"a keel is under the water",low[i]);
            over+=high[i]>=-.75;
        }
        shut(ground,t);
        ground.underside(right,n,next,nextThere);
        for (int j=0;j<=n;++j) { const auto i=std::size_t((j+1)*row); if (there[i+n+1]>.6f && nextThere[i+1]>.6f) apart=std::max(apart,std::fabs(double(low[i+n+1])-next[i+1])); }
    }
    check(tiles>3 && under>5000,"there are floes to look at",under);
    check(over>under*.97,"every keel has its floe above",double(over)/std::max(under,1));
    check(apart<.08,"keels of two tiles meet",apart);      // keels are metres deep and steep; floats counted from two middles differ by centimetres there
}
// Floating ice is no part of the ground: under it lies the bed at every size of the mesh, tiles meet, a tile carries about as much ice as
// its four parts, and the water of an icy coast has the ice of the sea off it, whatever the map says of the cells it shares with the land.
void decks() {
    Look look;
    look.sea=look.earth=true; look.seed=7;
    Fields maps;
    maps.width=256; maps.height.assign(256*128,-4000.f); maps.life.assign(128*64*3,0); maps.ground.assign(128*64*3,0);
    for (int y=0;y<64;++y) for (int x=0;x<128;++x) maps.life[std::size_t(y*128+x)*3+2]=x>=100 || (x>=96 && x<100) ? 0 : 215;       // land from column 100 on, without ice in the map from 96 on
    for (int y=0;y<128;++y) for (int x=200;x<256;++x) maps.height[std::size_t(y*256+x)]=300;
    Ground ground(look,std::move(maps),128);
    ground.afloat();
    check(ground.ice(direction(-62,(98.5/128-.5)*360))>.6,"the ice of the sea reaches the coast",ground.ice(direction(-62,(98.5/128-.5)*360)));
    constexpr int n=64, row=n+3;
    static Ground::Deck one[row*row], two[row*row];
    static double high[row*row];
    const auto mean=[&](const Tile& t) { double s=0; ground.deck(t,n,two); for (int j=1;j<=n+1;++j) for (int i=1;i<=n+1;++i) s+=two[j*row+i].share; return s/((n+1)*(n+1)); };
    double top=-1e9, apart=0, uneven=0;
    int floes=0;
    for (const int level : {4,8,12,14,16,18}) for (int k=0;k<4;++k) {
        double a=0, b=0;
        const int face=faceOf(direction(-62.36+k*.004,.07),a,b);
        const double q=std::ldexp(1.,level-1);
        const Tile t{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)}, right{face,level,t.x+1,t.y};
        ground.fill(t,n,high,nullptr);
        for (int i=0;level>4 && i<row*row;++i) top=std::max(top,high[i]);
        ground.deck(t,n,one);
        double whole=0;
        for (int j=1;j<=n+1;++j) for (int i=1;i<=n+1;++i) { const auto& d=one[j*row+i]; whole+=d.share; floes+=d.share>.5f; check(d.share>=0 && d.share<=1.001f && d.up<12,"a floe is a few metres thick",d.up); }
        double parts=0;
        for (int p=0;p<4;++p) parts+=mean({face,level+1,2*t.x+(p&1),2*t.y+(p>>1)})/4;
        uneven=std::max(uneven,std::fabs(whole/((n+1)*(n+1))-parts));
        ground.deck(right,n,two);
        for (int j=0;j<=n;++j) { const auto i=std::size_t((j+1)*row); if (one[i+n+1].share>.9f && two[i+1].share>.9f) apart=std::max(apart,std::fabs(double(one[i+n+1].up)-two[i+1].up)); }
    }
    // The great bergs of the Earth stand in open water, the pack beyond it is whole.
    {
        const double R=6371000; std::vector<BergLane> all; double a=0, b=0; const int face=faceOf(direction(-72,-40),a,b);
        for (int l=0;l<9 && all.size()<4;++l) { const double q=std::ldexp(1.,6); bergLanes({face,7,std::int32_t((a+1)*q)+l%3,std::int32_t((b+1)*q)+l/3},R,[](const Vec&) { return -4000.; },all); }
        check(!all.empty(),"great bergs round Antarctica",0);
        double inside=0, beyond=0; int seen=0;
        for (const auto& w : all) {
            const auto share=[&](double along,double side) {
                double x=0, y=0; const Vec v=normalize(w.at+w.along*along+w.side*side); const int f=faceOf(v,x,y), level=16; const double q=std::ldexp(1.,level-1);
                ground.deck({f,level,std::int32_t((x+1)*q),std::int32_t((y+1)*q)},n,two); double s=0; for (const auto& d:two) s+=d.share; return s/(row*row); };
            inside=std::max(inside,share(w.half+w.wide*.5,0)); beyond+=share(-w.half-w.wide*2.5,0); ++seen;
        }
        check(inside<.2,"open water behind a berg",inside); check(beyond/std::max(seen,1)>.5,"and ice before it",beyond/std::max(seen,1));
    }
    // On the line of the sea: what bears no ice lies under the water, else it is drawn as a floe without a colour, black, over the beach.
    int bare=0, iced=0; double lifted=-9;
    for (int k=0;k<8;++k) {
        double west=(98./128-.5)*360, east=(103./128-.5)*360; const double lat=-62.3+k*.05;
        for (int i=0;i<60;++i) { const double m=(west+east)/2; (ground.height(direction(lat,m),.3)<0 ? west : east)=m; }
        double a=0, b=0; const int face=faceOf(direction(lat,west),a,b), level=19; const double q=std::ldexp(1.,level-1);
        ground.deck({face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)},n,one);
        for (const auto& d:one) { iced+=d.share>.5f; if (d.there<=0) { ++bare; lifted=std::max(lifted,double(d.up)); } }
    }
    check(bare>200 && iced>200,"the coast has ice and beach",std::min(bare,iced));
    check(lifted<-1,"no floe where there is no ice",lifted);
    check(top<-1000,"under floating ice lies the bed",top);
    check(floes>5000,"there are floes from above",floes);
    check(apart<.05,"tops of two tiles meet",apart);
    check(uneven<.2,"a tile has as much ice as its parts",uneven);
}
// The crust of an icy moon: beside the edge two tiles share there is no step, frost and clear ice and dust fill the ground, and each has its place.
void crusts() {
    for (const bool young : {true,false}) {
        Look look;
        look.radiusM=young ? 1560800 : 2410300; look.pressurePa=0; look.icy=true; look.seed=5; look.coldC=-220; look.hotC=-140;
        if (young) { look.crust.salt=1; look.crust.clear=.2; look.crust.dust=.05; } else { look.crust.ridges=look.crust.chaos=0; look.crust.dust=.8; look.crust.pits=.5; }
        Fields maps;
        maps.width=256; maps.height.assign(256*128,0.f); maps.life.assign(128*64*3,0); maps.ground.assign(128*64*3,128);
        const Ground ground(look,std::move(maps),128);
        constexpr int n=64, row=n+3;
        static double one[row*row], two[row*row];
        static Cover here[row*row], there[row*row];
        double worst=0, most=0, least=2;
        for (const int level : {10,14,18,21}) for (const auto& [lat,lon] : {std::pair{7.756882,65.902039},{-40.,120.},{61.,-20.}}) {
            double a=0, b=0;
            const int face=faceOf(direction(lat,lon),a,b);
            const double q=std::ldexp(1.,level-1);
            const Tile t{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)}, right{face,level,t.x+1,t.y};
            ground.fill(t,n,one,here); ground.fill(right,n,two,there);
            const double step=t.side(look.radiusM)/n;
            for (int j=0;j<=n;++j) {
                const auto i=std::size_t((j+1)*row);
                check(one[i+n+1]==two[i+1],"tiles of a crust share their edge",one[i+n+1]-two[i+1]);
                worst=std::max({worst,std::fabs(one[i+n+2]-two[i+2])/step,std::fabs(one[i+n]-two[i])/step});
            }
            for (int j=1;j<=n+1;++j) for (int i=1;i<=n+1;++i) {
                const Cover& c=here[j*row+i];
                check(int(c.snow)+int(c.ice)<=257,"frost and clear ice share the ground",c.snow+c.ice);
                most=std::max(most,(c.snow+c.ice)/255.); least=std::min(least,(c.snow+c.ice)/255.);
            }
        }
        check(worst<.1,"no step beside the edge of two tiles of a crust",worst);
        check(most>.9 && least<.1,"a crust has white places and dusty ones",most-least);
    }
}
// A tile has the colour of its four parts on every level from orbit to the ground: else the levels lie side by side as squares.
void shades() {
    CrustKind salty{1,1,.7,.85,.16,.03,0,1,1,{.76,.56,.43},{.60,.50,.42}}, dusty{0,0,.55,1,.05,.90,.25,.7,0,{1,1,1},{.42,.37,.32},0,0,1};
    for (const auto& crust : {salty,dusty}) {
        Look look; look.radiusM=1560800; look.pressurePa=0; look.icy=true; look.seed=5; look.coldC=-220; look.hotC=-140; look.crust=crust; look.measuredColor=true;
        Fields maps; maps.width=256; maps.height.assign(256*128,0.f); maps.life.assign(128*64*3,0); maps.ground.assign(128*64*3,128); maps.seenWidth=256; maps.seen.assign(256*128*3,0);
        for (std::size_t i=0;i<maps.seen.size();i+=3) { maps.seen[i]=125; maps.seen[i+1]=113; maps.seen[i+2]=100; }
        const Ground ground(look,std::move(maps),128);
        constexpr int n=128, row=n+3; static double up[row*row]; static Cover is[row*row];
        const auto mean=[&](const Tile& t) { ground.fill(t,n,up,is); std::array<double,3> o{}; for (int j=1;j<=n;++j) for (int i=1;i<=n;++i) for (std::size_t c=0;c<3;++c) { const double v=is[j*row+i].color[c]/255.; o[c]+=v*v/(n*n); } return o; };
        double worst=0;
        for (int level=5;level<18;++level) for (const auto& [lat,lon] : {std::pair{-6.4,116.52},{31.,-20.}}) {
            double a=0, b=0; const int face=faceOf(direction(lat,lon),a,b); const double q=std::ldexp(1.,level-1);
            const Tile t{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)}; const auto whole=mean(t); std::array<double,3> parts{};
            for (int i=0;i<4;++i) { const auto p=mean({face,level+1,t.x*2+(i&1),t.y*2+(i>>1)}); for (std::size_t c=0;c<3;++c) parts[c]+=p[c]/4; }
            for (std::size_t c=0;c<3;++c) worst=std::max(worst,std::fabs(parts[c]/whole[c]-1));
        }
        check(worst<.15,"a tile of a crust has the colour of its parts",worst);
    }
}
}
int main() {
    bergs(); parts(); places(); tables(); fields(); keels(); decks(); crusts(); shades();
    if (!failures) std::puts("planet ice: ok");
    return failures!=0;
}
