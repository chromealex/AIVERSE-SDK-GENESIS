#pragma once
// Where the mouths, chimneys and lobes of lava of a volcano stand, to the centimetre: worked out by the worker that has the ground
// and sent to the viewer's layer (examples/world/Vents.h) as bytes. No renderer.
#include "Ground.h"
#include "Seabed.h"
#include <cstring>

namespace genesis::planet {

/// One mouth or one field of springs with its things. All things count from `at`, body axes, m.
struct VentCluster {
    double at[3];                           // on the bed
    float axis[3];                          // unit, along the crack
    std::int32_t fire=0, smoke=0, count=0;  // Volcano::Fire, Volcano::Smoke; how many VentThing follow
};
struct VentThing {
    enum Kind : std::int32_t { Chimney, Lobe, Melt, Seep, Mouth };      // Melt: open lava in a crack
    float at[3], size, turn, seed;
    std::int32_t kind=0;
};

/// The measured ground under the sea bed and the volcanoes, for whoever hands it heights.
inline Ground* groundOf(Surface* s) {
    for (;s;) {
        if (auto* g=dynamic_cast<Ground*>(s)) return g;
        if (auto* b=dynamic_cast<Seabed*>(s)) s=const_cast<Surface*>(&b->land());
        else if (auto* v=dynamic_cast<Volcanoes*>(s)) s=const_cast<Surface*>(&v->land());
        else return nullptr;
    }
    return nullptr;
}

/// Level of the tiles by which the clusters are asked for: about 10 km wide on the Earth.
inline int ventLevel(double radius) { return std::max(0,int(std::lround(std::log2(radius*kPi/2/10000)))); }

/// The clusters whose middle lies in a tile.
inline void growVents(const Surface& surface, const Tile& tile, std::vector<std::uint8_t>& out) {
    const auto* bed=dynamic_cast<const Seabed*>(&surface);
    const Volcanoes* all=bed ? bed->volcanoes() : nullptr;
    if (!all || !all->near(tile)) return;
    const double R=surface.radius();
    const auto inside=[&](Vec d) { double a, b; const int f=faceOf(d,a,b); const double q=std::ldexp(1.,tile.level-1); return f==tile.face && std::int32_t(std::floor((a+1)*q))==tile.x && std::int32_t(std::floor((b+1)*q))==tile.y; };
    const auto put=[&](const void* p, std::size_t n) { const auto* b=static_cast<const std::uint8_t*>(p); out.insert(out.end(),b,b+n); };
    for (std::size_t i=0;i<all->size();++i) {
        const Volcano& v=(*all)[i];
        std::uint32_t h=std::uint32_t(std::int64_t(v.lat*1e4))*0x9E3779B1u^std::uint32_t(std::int64_t(v.lon*1e4))*0x85EBCA77u;
        const auto next=[&] { h=(h^h>>15)*0x2C1B3C6Du+0x6D2B79F5u; const std::uint32_t t=(h^h>>14)*(h|61u); return (t^t>>12)/4294967296.; };
        const double co=std::cos(v.axis*kPi/180), si=std::sin(v.axis*kPi/180);
        const auto cluster=[&](bool fire) {
            const double east=fire ? v.fireEast : v.smokeEast, north=fire ? v.fireNorth : v.smokeNorth;
            const Vec d=all->at(i,east,north);
            if (!inside(d)) return;
            const auto place=[&](double e, double n) { const Vec q=all->at(i,east+e,north+n); return q*(R+surface.height(q,.05)); };
            const Vec mid=place(0,0), along=normalize(all->at(i,east+si,north+co)-d);
            std::vector<VentThing> things;
            const auto add=[&](std::int32_t kind, double e, double n, double size) { const Vec p=place(e,n)-mid; things.push_back({{float(p.x),float(p.y),float(p.z)},float(size),float(next()*2*kPi),float(next()),kind}); };
            if (fire) {
                if (v.fire==Volcano::Ash) add(VentThing::Mouth,0,0,3);
                else {
                    const bool crack=v.fire==Volcano::Fissure;
                    const double half=crack ? 52 : 5;
                    const auto across=[&](double a) { double best=0, low=1e30; for (double c=-4.6;c<=4.6;c+=.4) { const Vec q=all->at(i,east+a*si+c*co,north+a*co-c*si); const double y=surface.height(q,.3); if (y<low) { low=y; best=c; } } return best; };     // the bottom of the crack
                    for (double a=-half;a<=half;a+=.95) { const double c=across(a); add(VentThing::Melt,a*si+c*co,a*co-c*si,.75+.35*next()); }
                    const int lobes=crack ? 110 : 150;
                    for (int k=0;k<lobes;++k) {        // more of them close to the mouth, on both sides of a crack
                        const double q=next(), far=crack ? 1.6+6.5*q*q : 2.+13*q*std::sqrt(q), to=next()*2*kPi, a=crack ? (next()*2-1)*half : far*std::sin(to), c=crack ? (next()<.5 ? -far : far) : far*std::cos(to);
                        add(VentThing::Lobe,a*si+c*co,a*co-c*si,.28+.55*next());
                    }
                }
            } else if (v.chimneys==0 && v.smoke==Volcano::Carbonate) {
                // The towers of the Lost City are models of examples/places (tools/places/lost_city.py): warm water rises from their tips. East, north, height over the bed, radius of the mouth, m.
                static constexpr double tips[][4]={{3.8,1.8,60.1,.16},{12.4,-2.3,55.5,.14},{-3,-2.8,57.6,.12},{-10.7,3.8,50.7,.10},{-2.5,14.2,25.3,.10},{-7.2,14.1,16.1,.07},{55.2,15.9,26.4,.10},{46.9,14.9,29.2,.11},{57.1,-13,21.9,.10},{52,-14,19.5,.09}};
                const Vec up=normalize(mid); for (const auto& t:tips) { add(VentThing::Seep,t[0],t[1],t[3]); const Vec q=all->at(i,east+t[0],north+t[1])*R-mid; const double lift=length(mid)-R+t[2]; const float to[3]={float(q.x+up.x*lift),float(q.y+up.y*lift),float(q.z+up.z*lift)}; std::copy(to,to+3,things.back().at); }
            } else if (v.chimneys==0) for (int k=0;k<7;++k) { const double to=next()*2*kPi, r=9*std::sqrt(next()); add(VentThing::Seep,r*std::cos(to),r*std::sin(to),.3+.7*next()); }
            else for (int k=0;k<v.chimneys;++k) {       // the tallest stands in the middle
                const double to=k*2.39996+next()*.7, wide=v.smoke==Volcano::Gas ? 1.1 : 3.4, r=k ? wide*std::sqrt(k+.4)*(.8+.4*next()) : 0;
                add(VentThing::Chimney,r*std::cos(to),r*std::sin(to),std::max(.35,v.tallest*(k ? .22+.6*next()*next() : 1)));
                if (v.smoke==Volcano::Gas) { const double e=r*std::cos(to)+.6, n=r*std::sin(to); add(VentThing::Seep,e,n,.4+.5*next()); }
            }
            VentCluster c{{mid.x,mid.y,mid.z},{float(along.x),float(along.y),float(along.z)},fire ? v.fire : 0,fire ? 0 : v.smoke,std::int32_t(things.size())};
            put(&c,sizeof c); put(things.data(),things.size()*sizeof(VentThing));
        };
        if (v.fire!=Volcano::None) cluster(true);
        if (v.smoke!=Volcano::Clear) cluster(false);
    }
}
} // namespace genesis::planet
