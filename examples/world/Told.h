#pragma once
// What a thing in the scene tells of itself when somebody presses on it (docs/world-viewer.md, "What a thing is"): the numbers it was made from and nothing else, one flat object
// of JSON. The page turns them into words (examples/site/things.js). A layer answers with Layer::told(); World.cpp asks them all along one ray and keeps the nearest.
#include "Outline.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <cstdint>
#include <string_view>

namespace genesis::world {

class Told {
public:
    explicit Told(std::string_view kind={}) { if (!kind.empty()) text("kind",kind); }
    /// What nobody knows (NaN, infinity) is left out.
    Told& number(std::string_view key, double v) { if (!std::isfinite(v)) return *this; char t[40]; std::snprintf(t,sizeof t,"%.7g",v); return put(key,t); }
    Told& yes(std::string_view key, bool v) { return v ? put(key,"true") : *this; }
    Told& text(std::string_view key, std::string_view v) { std::string s="\""; for (char c:v) { if (c=='"' || c=='\\') s+='\\'; if (std::uint8_t(c)>=32) s+=c; } return put(key,s+'"'); }
    /// The outline of its model from the side, and the metres of that picture along the ground and up.
    Told& side(const Outline& o, double wide, double tall) { return o.empty() ? *this : text("outline",o.text()).number("along",wide).number("up",tall); }
    bool empty() const { return all_.empty(); }
    std::string json() const { return empty() ? std::string() : '{'+all_+'}'; }
private:
    Told& put(std::string_view key, std::string_view v) { if (!all_.empty()) all_+=','; ((all_+='"')+=key)+="\":"; all_+=v; return *this; }
    std::string all_;
};

/// Metres along a ray of length one to an upright ball, round about `up`: `wide` to the sides, `high` up and down; below zero: past it. From inside of it it is not hit.
template<class V, class Dot> double balloon(V from, V dir, V middle, V up, double wide, double high, const Dot& dot) {
    const V o=from-middle; const double ou=dot(o,up), du=dot(dir,up), w=1/std::max(wide*wide,1e-12), h=1/std::max(high*high,1e-12);
    const double a=(1-du*du)*w+du*du*h, b=(dot(o,dir)-ou*du)*w+ou*du*h, c=(dot(o,o)-ou*ou)*w+ou*ou*h-1, d=b*b-a*c; return c<=0 || d<0 || a<=0 ? -1 : (-b-std::sqrt(d))/a;
}
/// The same to a post that stands at `foot`.
template<class V, class Dot> double post(V from, V dir, V foot, V up, double wide, double high, const Dot& dot) {
    const V o=from-foot; const double ou=dot(o,up), du=dot(dir,up), a=1-du*du, b=dot(o,dir)-ou*du, c=dot(o,o)-ou*ou-wide*wide, d=b*b-a*c; if (c<=0 || a<1e-9 || d<0) return -1; const double t=(-b-std::sqrt(d))/a, y=ou+du*t; return t>0 && y>=0 && y<=high ? t : -1;
}

} // namespace genesis::world
