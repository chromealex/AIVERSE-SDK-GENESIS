#pragma once
// The picture inside the warship of Destroyer.h: the rooms of ShipRooms.h by the rays of DeckLayer.h, a program for each kind of room. Nothing is loaded and nothing is baked.
//
//   layer.init(phone);   able(dev, room) asks for its program and says whether it is there;   each frame: layer.prepare(place, frame, sun, rooms), inside the main pass: layer.draw(dev)
//
// What is hidden is not drawn: the list of rooms comes from ship::seen(), the farthest first, and each lies over the one behind it. A room is cut off where a door
// parts it from the next one, so two of them never meet. Two rays at an edge are enough here: the picture is gathered over frames anyway. From outside a room lies as deep as its opening, so whatever stands before that hides it.
#include "DeckLayer.h"
#include "ShipRooms.h"
#include "ShipRoomsLook.h"
#include "ShipWay.h"
#include <algorithm>
#include <cstdio>

namespace genesis::world::ship {
// The text of each kind of room, in the order of Kind.
inline constexpr const char* kWalls[kKinds]={kBridgeGlsl,kShaftGlsl,kQuartersGlsl,kHangarGlsl,kFightersGlsl,kReactorGlsl,kEngineGlsl,kCargoGlsl,kCorridorGlsl,kCouncilGlsl,kComputersGlsl,kCellsGlsl,kMedicalGlsl,kCabinGlsl,kArmouryGlsl,kPostGlsl};
inline constexpr const char* kPaints[kKinds]={kBridgeLook,kShaftLook,kQuartersLook,kHangarLook,kFightersLook,kReactorLook,kEngineLook,kCargoLook,kCorridorLook,kCouncilLook,kComputersLook,kCellsLook,kMedicalLook,kCabinLook,kArmouryLook,kPostLook};
}
namespace genesis::world {
class ShipLayer {
public:
    static constexpr int kWords=46;      // rows of the picture with the words: the levels, from 10 on what there is, from 20 on the signs over the doors
    static constexpr int sign(int room) { return 20+(room<ship::kFirstCorridor ? room : room-ship::kLevelCount); }
    /// Where the camera is, in the axes of the ship, and what moves.
    struct Place {
        Vec eye; deck::Way::Turn axes; int room=-1; const float (*open)[6]=nullptr; float lift=0, light=1; double jolt=0, speed=0; deck::vec4 panel{8,.118f,-1,0}, lamps{0,-1,-1,0};
    };
    static Place of(const ship::Crew& c) { Place p; p.eye=c.eye(); p.axes=c.axes(); p.room=c.room(); p.open=c.doors(); p.lift=c.door(); p.light=float(c.light()); p.jolt=c.jolt(); p.speed=c.trip().speed(); p.panel=c.panel(); p.lamps=c.lamps(); return p; }
    void init(bool phone) { phone_=phone; }
    static Vec turned(int turn, Vec v) { switch (turn) { case 0: return v; case 1: return {v.z,v.y,-v.x}; case 2: return {-v.x,v.y,-v.z}; default: return {-v.z,v.y,v.x}; } }
    bool able(gfx::Device& dev, int room) { return ready(dev,ship::kRooms[room].kind); }
    bool ready(gfx::Device& dev, int kind) {
        Program& p=kinds_[kind]; if (p.broken()) { if (error_.empty()) error_=p.error(); return false; }
        if (!p.valid()) { const std::string t=text(kind,phone_); Program::Desc d{t,1,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true,false,true}; d.scene=true; if (!p.init(dev,"inside the ship",std::move(d))) { error_=p.error(); return false; } }
        return p.ready(dev);
    }
    const std::string& error() const { return error_; }
    bool idle() const { return std::none_of(std::begin(kinds_),std::end(kinds_),[](const Program& p) { return p.valid(); }); }
    /// sun: to it, axes of the ship. rooms: ship::seen(), the farthest first.
    void prepare(const Place& w, const Frame& f, Vec sun, const std::vector<int>& rooms) {
        const Lens l=Lens::of(f); blocks_.clear();
        for (int i:rooms) {
            const auto& r=ship::kRooms[i]; const bool own=i==w.room, way=r.kind==ship::Corridor; Block u{}; const auto put=[&](Vec v, double k=0) { v=turned(r.turn,v); return float4{float(v.x),float(v.y),float(v.z),float(k)}; };
            u.x=put(w.axes.right); u.y=put(w.axes.up); u.z=put(w.axes.back); std::copy(l.wide,l.wide+4,&u.lens.x); std::copy(l.clip,l.clip+4,&u.clip.x);
            u.eye=put(w.eye-Vec{r.at[0],r.at[1],r.at[2]}); u.eye.y+=float(w.jolt); u.plan={w.room<0 || own ? 0.f : 1.f,0,w.light,float(std::fmod(f.seconds*60,64))};
            u.sun=put(sun); u.sun.w=(r.gate==1 && u.sun.x<-.02f) || (r.gate==2 && u.sun.y<-.02f) ? 1.f : 0.f;
            if (r.gate) u.gate={float(r.wide),float(r.tall),r.gate==2 ? float(r.start) : 0.f,r.gate==2 ? 1.f : 0.f};
            u.size={float(2*l.wide[1]/f.height),float(f.width)/float(f.height),float(std::fmod(f.seconds,3600)),1};
            const int level=levelOf(i); const auto& v=ship::kLevels[level]; const auto open=[&](int k) { return w.open ? w.open[level][k] : 0.f; };
            u.room={way ? w.lift : 0.f,float(i),way ? float(w.speed) : 0.f,0};
            for (int k=0;k<v.doors;++k) { if (way) u.door[k]={float(v.door[k].at),float(v.door[k].side),open(k),float(sign(v.door[k].room))}; else if (v.door[k].room==i) u.room.x=open(k); }
            if (way) { u.panel={w.panel.x,w.panel.y,w.panel.z,w.panel.w}; u.lift={w.lamps.x,w.lamps.y,w.lamps.z,w.lamps.w}; u.way={float(v.length),0,0,0}; }
            blocks_.push_back({r.kind,u});
        }
    }
    void draw(gfx::Device& dev) { for (const auto& [kind,u]:blocks_) { kinds_[kind].use(dev); dev.setTexture(0,words(dev)); dev.setUniforms(0,&u,sizeof u); dev.draw(3); } }
    std::size_t drawn() const { return blocks_.size(); }
    void clear() { blocks_.clear(); }
    /// kWide x kHigh*kWords pixels, one byte each (Lift.h).
    void write(std::vector<std::uint8_t> names) { names_=std::move(names); fresh_=true; }
    bool building(gfx::Device& dev) { bool any=false; for (auto& p:kinds_) any|=p.building(dev); return any; }
    void shutdown(gfx::Device& dev) { for (auto& p:kinds_) { p.shutdown(dev); p={}; } if (words_.valid()) dev.destroyTexture(words_); words_={}; blocks_.clear(); }

    /// The level a room belongs to.
    static int levelOf(int room) { for (int l=0;l<ship::kLevelCount;++l) { const auto& v=ship::kLevels[l]; if (v.corridor==room) return l; for (int k=0;k<v.doors;++k) if (v.door[k].room==room) return l; } return 0; }
    /// The whole fragment shader of a kind of room.
    static std::string text(int kind, bool phone) {
        const bool way=kind==ship::Corridor, craft=kind==ship::Hangar || kind==ship::Fighters; const auto n=[](const char* k, int v) { return std::string("#define ")+k+" "+std::to_string(v)+"\n"; };
        std::string t=std::string("#define SHIP\n#define ZERO int(dPlan.y)\n")+n("STEPS",phone ? 90 : 150)+n("SHADE",phone ? 14 : 30)+n("MIRROR",phone ? 36 : 64)+n("EDGE",2)+"#define SHARP .3\n"+"#define WORDS "+std::to_string(kWords)+".\n"+kPlaceGlsl+kBlock+kLensGlsl;
        t+=std::string(deck::kLiftGlsl)+"\n"+deck::kCommonGlsl+"\n"; if (craft) t+=deck::kCraftGlsl+"\n"; t+=std::string(ship::kPartsGlsl)+"\n"+ship::kWalls[kind]+"\nfloat deck(vec3 p){ return room(p); }\n"+doors(kind);
        t+=std::string(kMetalGlsl)+DeckLayer::kTools+kPlainGlsl+ship::kShipTools+ship::kPartsLook; if (way) t+=deck::kLiftLook; if (craft) t+=kCraftLook; if (kind>=ship::Council) t+=ship::kChamberLook; return t+ship::kPaints[kind]+DeckLayer::kDraw;
    }

private:
    /// Where a ray leaves by an open door, 1e9: nowhere; where it comes in from the other side of one, below zero: past it.
    static std::string doors(int kind) {
        if (kind==ship::Corridor) return R"(
float through(vec3 e,vec3 d,float s){ float t=(s*2.8-e.z)/d.z; if(t<0.) return -1.; vec3 g=e+d*t; g.z=s; float k=slot(g); if(k<-.5||g.y<0.) return -1.; vec4 w=dDoor[int(k)]; return w.z>0.&&hole(g.x-w.x,g.y)<0.?t:-1.; }
float doorOut(vec3 e,vec3 d){ if(abs(d.z)<1e-5||abs(e.z)>2.8) return 1e9; float t=through(e,d,sign(d.z)); return t<0.?1e9:t; }
float doorIn(vec3 e,vec3 d){ float s=sign(e.z); return d.z*s>-1e-5?-1.:through(e,d,s); }
)";
        const auto& d=ship::kDoors[kind]; char at[160]; std::snprintf(at,sizeof at,"#define DOOR vec3(%.4f,%.4f,%.1f)\n",d.x,d.high,double(d.side)); return std::string(at)+R"(
float through(vec3 e,vec3 d){ float t=(1.6-(e.x-DOOR.x)*DOOR.z)/(d.x*DOOR.z); if(t<0.) return -1.; vec3 g=e+d*t; g.y-=DOOR.y; return g.y>0.&&hole(g.z,g.y)<0.?t:-1.; }
float doorOut(vec3 e,vec3 d){ if(dRoom.x<=0.||d.x*DOOR.z>-1e-5) return 1e9; float t=through(e,d); return t<0.?1e9:t; }
float doorIn(vec3 e,vec3 d){ return dRoom.x<=0.||d.x*DOOR.z<1e-5?-1.:through(e,d); }
)";
    }
    gfx::TextureHandle words(gfx::Device& dev) {
        if (!fresh_ && words_.valid()) return words_; fresh_=false; if (words_.valid()) dev.destroyTexture(words_);
        const std::size_t whole=std::size_t(deck::lift::kWide*deck::lift::kHigh*kWords); if (names_.size()!=whole) names_.assign(whole,0);
        gfx::TextureDesc t; t.width=deck::lift::kWide; t.height=deck::lift::kHigh*kWords; t.format=gfx::PixelFormat::R8; t.data=names_.data(); t.mipmaps=true; t.label="ship words"; return words_=dev.createTexture(t);
    }
    struct Block { float4 x, y, z, lens, eye, plan, sun, size, room, gate, clip, panel, lift, way, door[6]; };
    // As in DeckLayer.h, but dPlan: 1 for a room seen through its door, zero, how bright, noise; dGate: see kTools; dDoor: Parts of ShipParts.h.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uX,uY,uZ,uLens,dEye,dPlan,dSun,dSize,dRoom,dGate,uClip,dPanel,dLift,dWay,dDoor[6]; };\n";
    Program kinds_[ship::kKinds]; std::vector<std::pair<int,Block>> blocks_; bool phone_=false, fresh_=true; std::string error_; std::vector<std::uint8_t> names_; gfx::TextureHandle words_;
};
} // namespace genesis::world
