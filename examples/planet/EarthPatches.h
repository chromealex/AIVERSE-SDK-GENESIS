#pragma once
// The patches of the Earth's ground (Patches.h): what stands in examples/places/earth.json and is not as the climate and the open heights would have it.
#include "Landmarks.h"
#include "Felled.h"
#include "Patches.h"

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
        const double out=std::hypot(x,y)-430-70*clouds(x,y,160,step,77)-9*clouds(x,y,14,step,78), in=ramp(2.5,-2.5,out); if (in<=0) return h;
        const double drift=clouds(x*.6+y*.3,y-x*.3,22,step,79);
        if (c) { const double k=.80+.10*drift; tint(*c,{k*.93,k*.97,k},in); lie(*c,{.snow=1},in); }
        return h+in*(.95+.05*drift*ramp(9,16,std::hypot(x,y)));
    }
};

inline std::vector<std::unique_ptr<Patch>> earthPatches() { std::vector<std::unique_ptr<Patch>> all; all.push_back(std::make_unique<PompeiiPatch>()); all.push_back(std::make_unique<AnakPatch>()); all.push_back(std::make_unique<RaftPatch>()); all.push_back(std::make_unique<IcePatch>()); return all; }
} // namespace genesis::planet
