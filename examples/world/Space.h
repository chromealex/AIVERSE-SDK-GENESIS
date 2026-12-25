#pragma once
// Where everything stands: one tree of bodies in true scale. Axes of space are the ICRF equator, metres, doubles.
#include "../planet/Tile.h"
#include <algorithm>
#include <string>
#include <vector>

namespace genesis::world {
using planet::Vec;
using planet::dot; using planet::cross; using planet::normalize; using planet::length; using planet::kPi;

struct Axes {
    Vec x{1,0,0}, y{0,1,0}, z{0,0,1};       // rows: the body's axes in space
    Vec in(Vec v) const { return {dot(x,v),dot(y,v),dot(z,v)}; }
    Vec out(Vec v) const { return x*v.x+y*v.y+z*v.z; }
};
inline Vec turned(Vec v, Vec about, double angle) {
    const double c=std::cos(angle), s=std::sin(angle);
    return v*c+cross(about,v)*s+about*(dot(about,v)*(1-c));
}

struct Body {
    enum Look { Point, Star, Giant, Globe, Rock, Hole, Neutron, Place, Station, Ship };      // Station: an armoured ball somebody built, Station.h has its forms. Ship: Destroyer.h; radius: of the ball round all of it. Place: light-years of stars or gas one flies into; radius: its middle, where the wheel ends, fit: how much wider all of it is
    std::string id;
    int parent=-1;                          // -1: the middle of the system
    Look look=Point;
    double radius=1, flat=0;                // m; flattening
    double a=0, e=0, m0=0, n=0;             // m; mean anomaly at the epoch, rad; rad a day
    Vec p, q;                               // of the ellipse, axes of the host that do not turn with it
    double pole[4]{0,90,0,0};               // right ascension, declination, turn at J2000, degrees a day
    bool faces=false;                       // keeps one side to the host
    float color[3]{.3f,.3f,.3f};            // mean reflectance, linear
    double rings[2]{0,0};                   // inner and outer, m
    double starK=5772, starG=274;           // of a star: K, m/s2
    float light[3]{1,1,1};                  // of a star beside the Sun's, linear, luminance 1
    bool stands=false; Vec stand;           // a place that turns with the host, its axes, m: a block in the rings
    Vec at;                                 // of a system's star, neutron star or black hole, from the Sun, m, axes of space
    double crowd=0;                         // of a star the page has put somewhere itself, where the catalogue has no neighbours for it: how close the stars stand there against the Sun's neighbourhood; 0: none are drawn (Sky.h)
    double fit=0;                           // how much wider than the body its overview is; 0: as wide as its rings
    bool paired=false;                      // of the first star of two that go round each other: a, e, p, q are of its own way round the point between them, which stands at `at`; axes as of its planets
    bool round=false;                       // goes round that point and not round the star
    bool shone=false;                       // lit by a giant beside whose star there is one more
    bool more=false;                        // of another star of the system: one more sun of its planets (Suns.h)
    bool lit=false;                         // of a black hole: its gas lights the planets that go round it (docs/film-planets.md)
    bool own=false;                         // a star with a layer of its own: Supergiant.h or Dwarf.h, not StarBody
    int mate=-1; bool drop=false;           // the star so close to it that gas goes over; is it drawn out by that one
    double fill=0;                          // the two share one envelope, how far it is filled between the inner and the outer potential, 0..1
    double wide=0;                          // m: how far what belongs to it reaches, a disc or a stream
    double spin=0, faceTurn=0; Vec face;    // of a star, see StarSpec; s in which the brighter half goes round
    bool gone=false;                        // taken out of the scene: its number stays, for numbers are never given twice
};

struct Space {
    std::vector<Body> bodies;
    double epoch=2451545;

    /// e over 1: an open way past the host, a hyperbola; a is then positive too, and the anomaly m0+n*days grows without an end.
    static Vec ellipse(const Body& b, double days) {
        if (b.e>1) { const double h=open(b,days); return b.p*(b.a*(b.e-std::cosh(h)))+b.q*(b.a*std::sqrt(b.e*b.e-1)*std::sinh(h)); }
        double m=std::remainder(b.m0+b.n*days,2*kPi), k=b.e<.8 ? m+b.e*std::sin(m) : std::copysign(kPi*.9,m);
        for (int i=0;i<12;++i) {
            const double d=(k-b.e*std::sin(k)-m)/(1-b.e*std::cos(k));
            k-=d; if (std::fabs(d)<1e-14) break;
        }
        return b.p*(b.a*(std::cos(k)-b.e))+b.q*(b.a*std::sqrt(1-b.e*b.e)*std::sin(k));
    }
    /// The hyperbolic anomaly.
    static double open(const Body& b, double days) {
        const double m=b.m0+b.n*days; double h=std::asinh(m/b.e);
        for (int i=0;i<40;++i) { const double d=(b.e*std::sinh(h)-h-m)/(b.e*std::cosh(h)-1); h-=d; if (std::fabs(d)<1e-14*std::max(1.,std::fabs(h))) break; }
        return h;
    }
    /// Axes that keep the pole and do not turn: x to the node of the body's equator, z to longitude 90 W.
    static Axes still(const Body& b) {
        const double a=b.pole[0]*kPi/180, d=b.pole[1]*kPi/180;
        const Vec n{-std::sin(a),std::cos(a),0}, up{std::cos(d)*std::cos(a),std::cos(d)*std::sin(a),std::sin(d)};
        return {n,up,cross(up,n)*-1};
    }
    Vec fromHost(int i, double jd) const {
        const Body& b=bodies[std::size_t(i)];
        if (b.stands) return axes(b.parent,jd).out(b.stand);
        if (b.a<=0) return b.at;
        const Vec v=ellipse(b,jd-epoch);
        if (b.parent<0) return b.at+(b.paired ? still(b).out(v) : v);
        const Body& host=bodies[std::size_t(b.parent)];
        return still(host).out(b.round && host.paired ? v-ellipse(host,jd-epoch) : v);
    }
    Vec place(int i, double jd) const {
        Vec v;
        for (;i>=0;i=bodies[std::size_t(i)].parent) v=v+fromHost(i,jd);
        return v;
    }
    /// The star that goes round a black hole or a neutron star; -1: none.
    int companion(int hole) const { for (std::size_t k=0;k<bodies.size();++k) if (bodies[k].parent==hole && bodies[k].look==Body::Star) return int(k); return -1; }
    /// Neutron stars and black holes: they bend the light, their own layers draw them.
    bool heavy(int i) const { return i>=0 && (bodies[std::size_t(i)].look==Body::Hole || bodies[std::size_t(i)].look==Body::Neutron); }
    /// A cluster of stars or a nebula: nothing to stand on and no ball to draw, a layer of its own draws it (Clusters.h, Nebulae.h).
    bool airy(int i) const { return i>=0 && bodies[std::size_t(i)].look==Body::Place; }
    /// A star, also a dead one that shines, or a black hole whose gas does: planets may go round it.
    static bool shines(const Body& b) { return b.look==Body::Star || b.look==Body::Neutron || (b.look==Body::Hole && b.lit); }
    /// The middle of the system: a star or a black hole.
    /// Of a craft, whose number stands past the list, there is none: -1.
    int root(int i) const { if (std::size_t(i)>=bodies.size()) return -1; while (i>=0 && bodies[std::size_t(i)].parent>=0) i=bodies[std::size_t(i)].parent; return i; }
    /// The star a body belongs to; of a star, itself; of a black hole, its companion; -1: none.
    int starOf(int i) const { if (std::size_t(i)>=bodies.size()) return -1; if (bodies[std::size_t(i)].look==Body::Hole) return companion(i); while (i>=0 && !shines(bodies[std::size_t(i)])) i=bodies[std::size_t(i)].parent; return i; }
    /// The widest orbit of a star in the system of star i, m; 0: it has one star.
    double breadth(int i) const {
        double wide=0; const int top=root(i);
        for (std::size_t k=0;k<bodies.size();++k) { const Body& b=bodies[k]; if (b.parent>=0 && b.a>0 && b.e<1 && shines(b) && root(int(k))==top) wide=std::max(wide,b.a*(1+b.e)); }
        return wide;
    }
    /// b seen from a. Common hosts are left out, so a moon's place near its planet keeps its millimetres.
    Vec from(int a, int b, double jd) const {
        std::vector<int> up;
        for (int i=a;i>=0;i=bodies[std::size_t(i)].parent) up.push_back(i);
        Vec v; int i=b;
        for (;i>=0 && std::find(up.begin(),up.end(),i)==up.end();i=bodies[std::size_t(i)].parent) v=v+fromHost(i,jd);
        for (int k:up) { if (k==i) break; v=v-fromHost(k,jd); }
        return v;
    }
    Axes axes(int i, double jd) const {
        const Body& b=bodies[std::size_t(i)];
        if (b.stands) return axes(b.parent,jd);
        Axes s=still(b);
        if (b.faces && b.a>0) {
            const Vec to=fromHost(i,jd)*-1, x=normalize(to-s.y*dot(s.y,to));
            return {x,s.y,cross(x,s.y)};
        }
        const double w=std::remainder(b.pole[2]+b.pole[3]*(jd-2451545),360.0)*kPi/180;
        const Vec t=s.z*-1, x=s.x*std::cos(w)+t*std::sin(w);
        return {x,s.y,cross(x,s.y)};
    }
};

} // namespace genesis::world
