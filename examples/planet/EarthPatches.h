#pragma once
// The patches of the Earth's ground (Patches.h): what stands in examples/places/earth.json and is not as the climate and the open heights would have it.
#include "Landmarks.h"
#include "Felled.h"
#include "Patches.h"
#include "Stoneworks.h"

namespace genesis::planet {
inline constexpr std::int32_t kPompeiiGround[]{
#include "PompeiiGround.inc"
};

/// The excavations: the ground the model was built on, dust and dry grass between its walls.
class PompeiiPatch final : public NetPatch {
public:
    PompeiiPatch() : NetPatch(40.7497,14.4848,{kPompeiiGround,116,62,-720,-480,16},70) {}
    double lay(double x, double y, double step, double h, Cover* c) const override {
        h=NetPatch::lay(x,y,step,h,c);
        if (c && x>-600 && x<970 && y>-230 && y<430) if (const double in=ramp(4,-3,beyond(town::kPompeii,x,y)+3*cloud(x,y,9,5)); in>0) {
            const double green=std::clamp(.42+.75*clouds(x,y,46,step,11),0.,1.), tone=1+.22*clouds(x,y,7,step,23);
            lie(*c,{.10,.9-.55*green,0,0,green*.55,0},in); tint(*c,{(.270-.165*green)*tone,(.222-.092*green)*tone,(.152-.097*green)*tone},in);
        }
        return h;
    }
};

/// Anak Krakatau after the collapse of December 2018: the open heights still have the old cone, 338 m high and with another shore. The shore, the old rim
/// and the vent are read off the picture of 20 September 2026; the rim is 164 m high (June 2023, doi 10.1007/s00445-026-01974-w), the young cone and the hollow
/// round it are by eye: nobody has published their heights since the eruptions of 2026.
inline constexpr Corner kAnakShore[]{{-73,1383},{-83,1323},{-173,1237},{-227,1227},{-257,1183},{-640,1097},{-640,1003},{-663,983},{-647,917},{-680,903},{-690,867},{-747,847},{-767,747},{-797,703},{-783,617},{-807,550},{-810,373},{-857,340},{-860,217},{-777,-20},{-737,-110},{-687,-210},{-643,-450},{-597,-530},{-440,-680},{-300,-745},{-193,-830},{-83,-860},{-70,-883},{153,-857},{240,-803},{340,-785},{600,-783},{753,-733},{860,-670},{970,-560},{1163,-450},{1263,-353},{1343,-253},{1453,-30},{1443,33},{1400,33},{1300,103},{1213,223},{1183,470},{1127,657},{997,790},{980,840},{923,870},{893,930},{547,1063},{130,1100},{57,1177},{50,1247},{70,1293},{0,1353}};
class AnakPatch final : public Patch {
public:
    AnakPatch() : Patch(-6.102,105.423,1950) {}
    double lay(double x, double y, double step, double h, Cover*) const override {
        const double out=beyond(kAnakShore,x,y), in=std::max(-out,0.); if (out>380) return h;
        if (out>0) return h+(std::min(h,-.22*out)-h)*ramp(380,180,out);
        // The rim of the old cone, open to the south-west.
        double rim=1e30, top=0; for (std::size_t i=1;i<std::size(kRim);++i) {
            const auto a=kRim[i-1], b=kRim[i]; const double ex=b.x-a.x, ey=b.y-a.y, t=std::clamp(((x-a.x)*ex+(y-a.y)*ey)/(ex*ex+ey*ey),0.,1.), r=std::hypot(x-a.x-ex*t,y-a.y-ey*t); if (r<rim) { rim=r; top=a.high+(b.high-a.high)*t; } }
        const double cx=x-kVent.x, cy=y-kVent.y, r=std::hypot(cx,cy), way=std::atan2(cy,cx); const bool within=beyond(kHollow,x,y)<0;
        const double gully=ramp(560,90,rim)*ramp(0,90,rim), cut=gully*(std::fabs(cloud(way*900,r*.12,34,3))*7+std::fabs(cloud(way*900,r*.2,11,5))*(step<9 ? 2.4 : 0));
        const double old=within ? std::max(top-.62*rim-ramp(0,40,rim)*std::fabs(cloud(x,y,26,9))*9,std::min(top,62+18*ramp(500,0,rim))) : top*std::pow(in/(in+rim+1e-6),.86+.5*rim/(rim+300))-cut;
        const double young=146*std::pow(in/(in+r+1e-6),1.12)-(within ? 0 : 400), flow=clouds(x,y,42,step,41)*ramp(20,120,in)*5;
        double o=std::max(within ? std::max(old,24*ramp(0,160,in)) : old,young+flow); o-=ramp(52,14,r)*(o-118);      // the vent
        return h+(1.2+std::max(o,0.)-h)*ramp(0,25,in);
    }
private:
    struct Rim { double x, y, high; }; static constexpr Corner kVent{-10,-55};
    static constexpr Rim kRim[]{{-600,560,34},{-420,560,58},{-150,555,96},{50,520,128},{230,330,150},{330,150,161},{420,40,164},{440,-140,150},{380,-300,118},{250,-480,70},{190,-640,34}};
    static constexpr Corner kHollow[]{{-600,560},{-420,560},{-150,555},{50,520},{230,330},{330,150},{420,40},{440,-140},{380,-300},{250,-480},{190,-640},{190,-900},{-900,-900},{-900,560}};
};

/// Between the trunks that float on Spirit Lake there is dark water; from afar the picture has both in one colour.
class RaftPatch final : public Patch {
public:
    RaftPatch() : Patch(felled::kLakeLat,felled::kLakeLon,3000) {}
    double lay(double x, double y, double step, double h, Cover* c) const override {
        if (!c || step>7) return h;
        const double in=std::max(ramp(25,-15,beyond(felled::kRaftEast,x,y)),ramp(25,-15,beyond(felled::kRaftWest,x,y)))*ramp(7,3,step); if (in>0) { tint(*c,{.016,.022,.022},in); lie(*c,{},in); }
        return h;
    }
};

/// Lake Chebarkul round the hole of 15 February 2013: snow on ice, a sheet with a ragged edge in the lake as it is now. The hole is the model chebarkul.
class IcePatch final : public Patch {
public:
    IcePatch() : Patch(54.95966,60.32087,620) {}
    double lay(double x, double y, double step, double h, Cover* c) const override {
        const double in=ramp(3,-1,beyond(town::kChebarkulIce,x,y)); if (in<=0) return h;
        const double drift=clouds(x*.6+y*.3,y-x*.3,22,step,79);
        if (c) { const double k=.80+.10*drift; tint(*c,{k*.93,k*.97,k},in); lie(*c,{.snow=1},in); }
        const double r=std::hypot(x,y); return h+in*(.95+.05*drift*ramp(9,16,r))-(step<1.5 ? .7*ramp(4.5,3.8,r) : 0);      // the water of the hole is the model's
    }
};

/// Santorini: the walls of the caldera show lava, slag and ash one over another, pale pumice of the last great blast on top; Nea and Palea Kameni are bare
/// lava. Where the walls are says the picture; the beds, their thickness and colours are drawn after descriptions, not measured.
class SantoriniPatch final : public Patch {
public:
    SantoriniPatch() : Patch(36.404,25.396,8500) {}
    double lay(double x, double y, double step, double h, Cover* c) const override {
        if (!c || h<.5 || (x>4000 && y<-2200)) return h;
        if (std::hypot(x+100,y-100)<1900) { lie(*c,{.rock=1},.9); tint(*c,{.060,.053,.047},.55); return h; }
        const double wall=ramp(.40,.75,c->rock/255.); if (wall<=0) return h;
        const double e=h+26*clouds(x,y,1500,step,31)+3*clouds(x,y,130,step,32), bed=std::floor(e/9), in=e/9-bed; const auto own=[&](int k) { return (cloud(bed*7.31+k*3.7,k*11.3+.37,1,33)+1)*.5; };
        static constexpr double kKinds[5][3]{{.062,.054,.050},{.105,.092,.083},{.170,.068,.042},{.215,.180,.140},{.400,.360,.300}};
        const double high=ramp(110,250,e), pick=own(1)+.32*high-.12; const auto& rgb=kKinds[pick<.36 ? 0 : pick<.52 ? 1 : pick<.61 ? 2 : pick<.82 ? 3 : 4];
        const double edge=ramp(0,.10,in)*ramp(1,.92,in), rub=.82+.28*clouds(x,y,24,step,34); const double seen=wall*ramp(60,18,step)*(.35+.5*edge); tint(*c,{rgb[0]*rub,rgb[1]*rub,rgb[2]*rub},seen);
        return h;
    }
};

/// Cenote Chen-Ha of the ring round Chicxulub: the shore is of the open map, the wall of limestone round the water and its height are by eye.
inline constexpr Corner kCenote[]{{39,-22},{28,-35},{14,-44},{-2,-49},{-19,-47},{-35,-40},{-47,-28},{-54,-12},{-56,5},{-51,22},{-43,35},{-30,45},{-15,51},{1,52},{17,46},{30,37},{39,25},{45,9},{43,-8}};
class CenotePatch final : public Patch {
public:
    CenotePatch() : Patch(20.68929,-89.87651,120) {}
    double lay(double x, double y, double step, double h, Cover* c) const override {
        const double rough=1.6*clouds(x,y,14,step,51)+.5*clouds(x,y,3,step,52), out=beyond(kCenote,x,y)-1.2-rough, in=ramp(2.6,0,out);
        if (c && out<9) {
            const double k=.30+.07*clouds(x,y,6,step,53)-.10*clouds(x*.4,y*.4,2,step,54), wall=ramp(4.5,2.2,out); tint(*c,{k*1.04,k*.97,k*.84},wall*.85); lie(*c,{.rock=1},wall);
            const std::uint8_t trees=c->trees; c->trees=std::uint8_t(trees*ramp(3,9,out));
        }
        return h-8.5*in;
    }
};

/// The Great Blue Hole in Lighthouse Reef, Belize: 318 m across and 124 m deep (measured); a rim of living coral just under the water with two gaps, a bright
/// lagoon round it. The open heights have low land there. The ledge at 40 m stands for the caves with stalactites; ledge, slope of the wall, gaps and the lagoon's bed are by eye.
class BlueHolePatch final : public Patch {
public:
    static constexpr double kRadius=159, kDepth=124;
    BlueHolePatch() : Patch(17.31528,-87.53444,2200) {}
    double lay(double x, double y, double step, double h, Cover* c) const override {
        const double r=std::hypot(x,y), in=ramp(2200,1500,r); if (in<=0) return h;
        const double way=std::atan2(y,x), out=r-kRadius-4*cloud(std::cos(way)*90,std::sin(way)*90,34,61), gap=std::max(ramp(.16,.05,std::fabs(way-1.45)),ramp(.13,.04,std::fabs(way+.35)));
        const double coral=.7*std::fabs(clouds(x,y,24,step,62)), crest=ramp(-3,6,out)*ramp(70,26,out)*(1-gap), bed=-4.2+1.1*clouds(x,y,260,step,63), rim=-1.1+coral;
        double o=bed+(std::min(rim,-.35)-bed)*crest;
        // The wall falls to the ledge at 40 m and on to the cone of silt. Each part is some 15 m wide: a sheer one stood as a comb of teeth between two steps
        // of the mesh, and nothing here asks for the step but the noise, else tiles of two levels part at their edge.
        const double upper=ramp(3,-12,out), lower=ramp(-16,-36,out), foot=ramp(-36,-90,out);
        o+=(-39-2*cloud(std::cos(way)*90,std::sin(way)*90,20,66)-o)*upper; o+=(-(94+(kDepth-94)*foot)-1.5*clouds(x,y,18,step,64)*foot-o)*lower;
        if (c) {
            const double reef=std::max(crest,.55*ramp(.15,.5,clouds(x,y,120,step,65))*ramp(20,60,out)), deep=ramp(2,-8,out);
            lie(*c,{.sand=1},in); tint(*c,{.62,.60,.50},in); lie(*c,{.sand=.35,.rock=.65},reef*in); tint(*c,{.23,.19,.11},reef*in*.8); lie(*c,{.sand=.4,.rock=.6},deep*in); tint(*c,{.17,.17,.15},deep*in);
        }
        return h+(o-h)*in;
    }
};

/// The straits with whirlpools (Vortices.h). The open heights have still water of no depth there, and over the Gulf of Corryvreckan a smooth false land from shore to
/// shore. This only takes away: a channel along the middle line of the water as the coasts beside it show it. How deep the middle is stands in the
/// sources (docs/sea.md), the shape of the bed is by eye.
struct Strait { const char* id; double lat, lon, wide, deep; int points; double line[5][2]; };      // half of its width, metres; latitude and longitude along it
inline constexpr Strait kStraits[]{
    {"saltstraumen",67.2330,14.6105,115,31,4,{{67.2396,14.6040},{67.2330,14.6105},{67.2300,14.6152},{67.2262,14.6250}}},
    {"moskstraumen",67.8000,12.8300,1500,50,3,{{67.8300,12.7400},{67.8000,12.8300},{67.7800,12.9200}}},
    {"corryvreckan",56.1553,-5.7120,560,80,5,{{56.1425,-5.7470},{56.1540,-5.7540},{56.1546,-5.7120},{56.1546,-5.6850},{56.1400,-5.6830}}},
    {"naruto",34.2383,134.6517,430,80,3,{{34.2620,134.6440},{34.2390,134.6520},{34.2220,134.6620}}},
};
class StraitPatch final : public Patch {
public:
    explicit StraitPatch(const Strait& s) : Patch(s.lat,s.lon,far(s)), s_(s) {}
    double lay(double x, double y, double step, double h, Cover* c) const override {
        double best=1e9; for (int i=0;i+1<s_.points;++i) { double a[2], b[2]; at(s_,i,a); at(s_,i+1,b);
            const double dx=b[0]-a[0], dy=b[1]-a[1], t=std::clamp(((x-a[0])*dx+(y-a[1])*dy)/(dx*dx+dy*dy),0.,1.); best=std::min(best,std::hypot(x-a[0]-dx*t,y-a[1]-dy*t)); }
        // The names on the map make a narrow strait a creek, brown with silt; measured from above (Murk.h) the sea is clear at all four.
        if (c && c->silt) c->silt=std::uint8_t(c->silt*(1-ramp(s_.wide*3,s_.wide*1.3,best)));
        const double W=s_.wide, in=ramp(W,W*.35,best+W*.35*clouds(x,y,W*1.6,std::max(step,W*.4),82)); if (in<=0) return h;
        const double bed=-s_.deep*(.9+.1*clouds(x,y,W*.5,step,81))*in; if (bed>=h) return h;
        if (c) { lie(*c,{.sand=.3,.rock=.7},ramp(0,.15,in)); tint(*c,{.16,.15,.13},ramp(0,.15,in)*.7); c->trees=0; }
        return h+(bed-h)*ramp(0,.35,in);
    }
private:
    const Strait& s_;
    static void at(const Strait& s, int i, double (&o)[2]) { const double k=6371000*kPi/180; o[0]=(s.line[i][1]-s.lon)*k*std::cos(s.lat*kPi/180); o[1]=(s.line[i][0]-s.lat)*k; }
    static double far(const Strait& s) { double m=0; for (int i=0;i<s.points;++i) { double p[2]; at(s,i,p); m=std::max(m,std::hypot(p[0],p[1])); } return m+s.wide*3; }
};

inline std::vector<std::unique_ptr<Patch>> earthPatches() { std::vector<std::unique_ptr<Patch>> all; all.push_back(std::make_unique<PompeiiPatch>()); all.push_back(std::make_unique<AnakPatch>()); all.push_back(std::make_unique<RaftPatch>()); all.push_back(std::make_unique<IcePatch>()); all.push_back(std::make_unique<SantoriniPatch>()); all.push_back(std::make_unique<CenotePatch>()); all.push_back(std::make_unique<BlueHolePatch>()); all.push_back(std::make_unique<stones::GizaPatch>()); for (int i=1;i<3;++i) all.push_back(std::make_unique<stones::WallPatch>(i)); for (const auto& s:kStraits) all.push_back(std::make_unique<StraitPatch>(s)); return all; }
} // namespace genesis::planet
