#pragma once
// How a tree stands on a slope, and the roots of the trees that come as files. No renderer here.
//
// A model is made for level ground. On a slope the foot of a plant follows the ground: what is low goes down with it, the more the nearer to the
// ground, and the trunk and the crown above stay as they are. Downhill the foot and its roots reach farther. Uphill only the trunk rises with the ground, for there
// roots and stilts run into the hill, as they would.
// The shader (kGlsl) and the code for what is within arm's reach (laid()) say the same. The slope itself comes with the tree: planet::fallOf().
#include "../planet/Wood.h"
#include <algorithm>
#include <cmath>
#include <string_view>
#include <vector>

namespace genesis::world::roots {
using planet::Vec;

/// p: metres in the axes of the tree, y up; sx, sz: how the ground rises along its x and z; H: its height; n: the way a surface there looks, not of unit length afterwards.
inline Vec laid(Vec p, double sx, double sz, double H, Vec* n=nullptr) {
    const double r=std::hypot(p.x,p.z); if ((sx==0 && sz==0) || r<1e-5 || p.y>=.1*H+.14*H*(std::fabs(sx)+std::fabs(sz))) return p;      // the trunk and the crown stay
    const double fall=-(sx*p.x+sz*p.z)/r, k=1+(1-planet::wood::smooth(0,.1*H,p.y))*fall*(fall>0 ? .45*(1-planet::wood::smooth(.15,.30,r/H)) : .25), q=r*k/(H*(fall>0 ? .30 : .06)), far=r*k/std::sqrt(std::sqrt(1+q*q*q*q));       // so far from the axis and no farther; w: a low bough or the end of a frond does not sink with the roots under it, which are no longer than .27 H
    const double d=-fall*far, w=(fall>0 ? 1-planet::wood::smooth(.27,.36,r/H) : 1)*(1-planet::wood::smooth(0,1,p.y/((fall>0 ? std::min(1.5*std::fabs(d),H*(.12-.09*planet::wood::smooth(.08,.22,r/H))) : 2.2*std::fabs(d))+.001))); if (n) { n->x-=sx*w*n->y; n->z-=sz*w*n->y; }
    return {p.x*k,p.y+d*w*(fall>0 ? 1.05 : 1),p.z*k};
}
/// The slope along the axes of a tree with the number a: axes() of the shader turns it so. The code is planet::fallOf().
inline void along(int code, float a, double& sx, double& sz) {
    double e, f; planet::fallFrom(code,e,f); const double c=std::cos(a*39.7f), s=std::sin(a*39.7f); sx=e*c+f*s; sz=f*c-e*s;
}
inline constexpr const char* kGlsl=R"(
vec2 rootFall(float code,float a){ if(code<.5) return vec2(0.); code-=1.; vec2 g=(vec2(mod(code,511.),floor(code/511.))-255.)/170.; float t=a*39.7, c=cos(t), s=sin(t); return vec2(g.x*c+g.y*s,g.y*c-g.x*s); }
vec3 rootLaid(vec3 p,vec2 s,float H,inout vec3 n){ float r=length(p.xz); if(s==vec2(0.)||r<1e-5) return p; float fall=-dot(s,p.xz)/r, down=step(0.,fall), k=1.+(1.-smoothstep(0.,.1*H,p.y))*fall*mix(.25,.45*(1.-smoothstep(.15,.30,r/H)),down), q=r*k/(H*mix(.06,.30,down));
  float d=-fall*r*k/sqrt(sqrt(1.+q*q*q*q)), w=(1.-down*smoothstep(.27,.36,r/H))*(1.-smoothstep(0.,1.,p.y/(mix(2.2*abs(d),min(1.5*abs(d),H*(.12-.09*smoothstep(.08,.22,r/H))),down)+.001))); n.xz-=s*w*n.y; return vec3(p.x*k,p.y+d*w*(1.+.05*down),p.z*k); }
)";

/// Surface roots of a kind of tree. length, thick, high: in radii of its foot; forks: how many roots of ten part.
struct Style { int count=0; double length=0, thick=0, high=0, wander=.5; int forks=0; };
inline Style style(std::string_view n) {
    if (n=="spruce" || n=="pine" || n=="blue-spruce") return {7,7.5,.30,.55,.7,7};      // a wide flat plate
    if (n=="redwood" || n=="cloudtree") return {9,3.6,.26,.70,.5,6};                    // short against so thick a trunk
    if (n=="cocos" || n=="frondtree") return {15,3.4,.13,.18,.6,0};                     // a mat of cords, none thick
    if (n=="baobab") return {6,3.0,.30,.50,.6,5};
    if (n=="birch" || n=="silver-birch" || n=="poplar" || n=="fever-tree") return {6,7,.27,.45,.8,5};
    if (n=="umbrella-acacia") return {5,9,.27,.40,.5,4};                                // far, for water
    if (n=="column") return {6,4,.16,.15,.9,3};
    if (n=="skyroof" || n=="terrace") return {6,6,.16,.30,.8,8};                        // between its boards
    if (n=="woven") return {9,2.6,.13,.30,.7,7};                                        // stems plaited into one, each on roots of its own
    if (n=="fern" || n=="shrub" || n=="thorn-bush" || n=="elder") return {};            // bushes, no trunk to hold
    return {7,6.2,.32,.60,.7,8};                                                        // broad trees
}
struct Node { Vec at; double r; };
/// The axes of the roots over level ground. foot: radius of the trunk there, metres; seed: another tree, other roots. Each begins inside the trunk,
/// lies half in the earth and ends below it. H: height of the tree: laid() takes roots down a slope so far and no farther.
inline std::vector<std::vector<Node>> grown(const Style& s, double foot, double H, int seed) {
    std::vector<std::vector<Node>> all; if (s.count<1 || foot<=0) return all;
    const auto luck=[&](int i, int k) { return double(planet::wood::hash(seed+77,i,k,5)>>8)/16777216; };
    const auto run=[&](Vec at, double a, double r, double length, double high, int n, int id) {
        std::vector<Node> l; const double p1=luck(id,1)*6.28, p2=luck(id,2)*6.28;
        for (int i=0;i<=n;++i) {
            const double q=double(i)/n, y=high*std::pow(std::max(0.,1-q*3.2),1.7)+r*(.30-1.75*q*q)+r*.22*std::sin(q*9+p1)*q*(1-q)*4;
            l.push_back({{at.x,(high>0 ? 0 : at.y*(1-q))+y,at.z},r*(1-.72*q)});
            const double h=a+s.wander*(.55*std::sin(q*4+p1)-.55*std::sin(p1)+.22*std::sin(q*11+p2)-.22*std::sin(p2)); at.x+=std::cos(h)*length/n; at.z+=std::sin(h)*length/n;
        }
        return l;
    };
    const double spin=luck(0,9)*6.28;
    for (int i=0;i<s.count;++i) {
        const double a=spin+6.283185*(i+.55*(luck(i,3)-.5))/s.count, r=std::min(foot*s.thick,.014*H)*(.75+.5*luck(i,4)), length=std::min(foot*s.length,.14*H)*(.65+.7*luck(i,5));
        const auto l=run({std::cos(a)*foot*.55,0,std::sin(a)*foot*.55},a,r,length,foot*s.high*(.8+.4*luck(i,6)),9,i*8); all.push_back(l);
        if (luck(i,7)*10<s.forks) { const Node& b=l[std::size_t(3+int(luck(i,8)*2.99))]; const double side=luck(i,10)<.5 ? -1 : 1; all.push_back(run(b.at,a+side*(.5+.4*luck(i,11)),b.r*.72,length*.5,0,6,i*8+4)); }
    }
    return all;
}
} // namespace genesis::world::roots
