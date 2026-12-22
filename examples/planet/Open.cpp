// The ground of a planet from the files genesis_globe wrote, unpacked by the page, and of a small body from its mesh.
#include "Ground.h"
#include "Rock.h"
#include "Seabed.h"
#include <charconv>
#include <cstdlib>
#include <map>
#include <string>

namespace genesis::planet {
namespace {
// Every number, word and switch of a JSON text under its path: "air.starK", "ground.soil.0". Our own files only: a text
// that is not JSON gives fewer entries, never a fault.
class Paths {
public:
    explicit Paths(std::string_view text) : t(text) { value({},0); }
    double number(const std::string& path,double other=0) const {
        const auto i=all.find(path);
        if (i==all.end()) return other;
        char* end=nullptr;
        const double v=std::strtod(i->second.c_str(),&end);      // from_chars reads no doubles in Apple's library
        return end==i->second.c_str() ? other : v;
    }
    std::string word(const std::string& path) const { const auto i=all.find(path); return i==all.end() ? std::string() : i->second; }
    bool yes(const std::string& path) const { return word(path)=="true"; }
    bool has(const std::string& path) const { return all.contains(path); }
    Color color(const std::string& path,Color other) const {
        if (!has(path+".2")) return other;
        return {float(number(path+".0")),float(number(path+".1")),float(number(path+".2"))};
    }

private:
    std::string_view t;
    std::size_t at=0;
    std::map<std::string,std::string> all;
    void blank() { while (at<t.size() && (t[at]==' ' || t[at]=='\n' || t[at]=='\r' || t[at]=='\t')) ++at; }
    bool take(char c) { blank(); if (at<t.size() && t[at]==c) { ++at; return true; } return false; }
    std::string text() {
        std::string s;
        while (at<t.size() && t[at]!='"') { if (t[at]=='\\') ++at; if (at<t.size()) s+=t[at++]; }
        ++at;
        return s;
    }
    void value(const std::string& path,int depth) {
        if (depth>16) { at=t.size(); return; }
        const auto below=[&](const std::string& name) { return path.empty() ? name : path+"."+name; };
        if (take('{')) {
            while (at<t.size() && !take('}')) { take(','); if (!take('"')) { at=t.size(); return; } const auto name=text(); take(':'); value(below(name),depth+1); }
        } else if (take('[')) {
            for (int i=0;at<t.size() && !take(']');++i) { take(','); value(below(std::to_string(i)),depth+1); }
        } else if (take('"')) all[path]=text();
        else {
            const auto from=at;
            while (at<t.size() && t[at]!=',' && t[at]!='}' && t[at]!=']' && t[at]>' ') ++at;
            if (at==from) { at=t.size(); return; }
            all[path]=std::string(t.substr(from,at-from));
        }
    }
};
std::vector<std::uint8_t> three(const Picture& p) {
    std::vector<std::uint8_t> o;
    if (!p.rgba) return o;
    const auto n=std::size_t(p.width)*std::size_t(p.height);
    o.resize(n*3);
    for (std::size_t i=0;i<n;++i) for (std::size_t c=0;c<3;++c) o[i*3+c]=p.rgba[i*4+c];
    return o;
}
} // namespace

std::unique_ptr<Surface> open(const Maps& m) {
    const Paths g(m.globe);
    if (!m.relief || m.width<8 || m.height*2!=m.width || !g.has("radiusKm")) return nullptr;
    Look l;
    l.radiusM=g.number("radiusKm")*1000; l.gravityG=g.number("gravityG",1); l.rainMm=g.number("rainMm");
    l.pressurePa=g.number("pressurePa"); l.coldC=g.number("warmC.0"); l.hotC=g.number("warmC.1");
    l.craterShare=g.number("craters",1);
    const auto seed=g.word("seed");
    std::from_chars(seed.data(),seed.data()+seed.size(),l.seed);
    l.sea=g.has("sea") && g.word("sea")!="none" && g.number("shares.ocean")>0;
    l.cratered=g.yes("cratered"); l.overcast=g.yes("overcast"); l.icy=g.word("ground.kind")=="ice"; l.earth=g.word("name")=="Earth";
    l.measuredRelief=g.word("relief")=="measured"; l.measuredColor=g.word("color")=="measured";
    l.soil=g.color("ground.soil",l.soil); l.rock=g.color("ground.rock",l.rock); l.sand=g.color("ground.sand",l.sand);
    l.canopy=g.has("plants.canopy.habit"); l.herbs=l.canopy || g.has("plants.ground.habit");
    if (l.canopy) { l.crownM=g.number("plants.canopy.crownM",8); l.leaf=g.color("plants.canopy.leafColor",{}); }
    l.herb=g.color("plants.ground.leafColor",l.leaf);
    Fields f;
    f.width=m.width;
    f.height=Fields::heights({m.relief,std::size_t(m.width)*std::size_t(m.height)*2},m.width);
    f.life=three(m.life); f.ground=three(m.ground);
    // The packing of the pictures puts blue, which means ice, along coasts. No ice outlives a warm month above 13 C.
    if (f.life.size()==f.ground.size()) for (std::size_t i=0;i<f.life.size();i+=3) {
        const double warm=l.coldC+(l.hotC-l.coldC)*f.ground[i+1]/255.0, t=std::clamp((warm-8)/5,0.0,1.0);
        f.life[i+2]=std::uint8_t(std::max(f.life[i+2]-8,0)*(255/247.0)*(1-t*t*(3-2*t)));
    }
    if (m.color.rgba && m.color.height*2==m.color.width) { f.seen=three(m.color); f.seenWidth=m.color.width; }
    if (!f.whole()) return nullptr;
    if (!l.sea) return std::make_unique<Ground>(l,std::move(f));
    Seabed::Model s;
    s.seed=std::uint32_t(std::uint64_t(double(l.seed))%100003); s.coldC=l.coldC; s.hotC=l.hotC; s.rock={l.rock.r,l.rock.g,l.rock.b}; s.width=f.width/2;
    if (l.earth) s.reefY=.5;
    for (std::size_t i=0;i<f.life.size();i+=3) { s.warmth.push_back(f.ground[i+1]); s.ice.push_back(f.life[i+2]); }
    return std::make_unique<Seabed>(std::make_unique<Ground>(l,std::move(f)),std::move(s));
}

std::unique_ptr<Surface> openRock(const Shape& m) {
    const Paths g(m.body);
    const double km=g.number("facts.radiusKm");
    if (!m.mesh || !(km>0)) return nullptr;
    RockLook l;
    l.radiusM=km*1000;
    l.craters=g.number("view.craters",.8); l.grit=g.number("view.grit",.5); l.start=g.number("view.start",.06); l.spots=g.number("view.spots",.10);
    const auto id=g.word("id");
    l.seed=std::uint32_t(id.size()*131+(id.empty() ? 0u : unsigned(static_cast<unsigned char>(id[0]))));
    const Color c=g.color("view.color",{l.color[0],l.color[1],l.color[2]});
    l.color[0]=c.r; l.color[1]=c.g; l.color[2]=c.b;
    RockSkin skin;
    if (m.color.rgba && m.color.width>1 && m.color.height>1) skin={m.color.width,m.color.height,three(m.color)};
    auto rock=std::make_unique<Rock>(l,std::span(m.mesh,m.size),std::move(skin));
    if (!rock->whole()) return nullptr;
    return rock;
}
} // namespace genesis::planet
