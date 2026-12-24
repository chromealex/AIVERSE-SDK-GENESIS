#pragma once
// A piece of the woods of an invented planet, to judge its plants together and not one by one: some forty of them on 40 x 40 m, by storey and
// share as herbarium::make gives them, with a carpet of the floor's herbs, and more of the tall ones round about, so that the wood has no end.
#include "Tracer.h"
#include "SamplesWorld.h"
#include "../../src/FloraGrow.h"

namespace genesis::florist {
struct Grove {
    std::vector<aiverse::genesis::herbarium::Species> species; std::vector<Model> models; Scene scene; V eye{-3,1.7,19}, look{0,4.4,0}; int plants=0, herbs=0;
    /// size: pixels of an atlas; fromAbove: the crowns are the near thing, and the wood reaches farther. Everything is drawn by lot from the seed of the planet.
    Grove(const aiverse::genesis::herbarium::Input& in, int size, int seed=1, bool fromAbove=false) {
        using namespace aiverse::genesis::herbarium; for (auto& s:make(in,20)) if (!s.land) species.push_back(std::move(s)); for (const auto& s:species) models.push_back(grow(s.genome,size,s.storey<=Storey::understorey ? 2 : 1));
        Dice d(in.seed^std::uint64_t(seed)*0x517cc1b727220a95ull); struct Spot { double x, z, r; int storey; }; std::vector<Spot> taken; const double aim=std::atan2(look.x-eye.x,look.z-eye.z);
        // r: what a plant keeps free of others of its kind and taller; the smaller may stand under the larger.
        const auto put=[&](Storey z, int count, double r, double half, bool near, double least=0, double size0=1) { std::vector<std::size_t> of; double all=0; for (std::size_t i=0;i<species.size();++i) if (species[i].storey==z) { of.push_back(i); all+=species[i].share; } if (of.empty()) return; int done=0; for (int tryIt=0;tryIt<count*40 && done<count;++tryIt) {
                const double x=d.in(-half,half), y=d.in(-half,half); if (std::max(std::fabs(x),std::fabs(y))<least) continue; bool free_=true; for (const auto& t:taken) { const double o=std::hypot(t.x-x,t.z-y); if (o<(t.storey<=int(Storey::middle) && int(z)<=int(Storey::middle) ? std::max(r,t.r) : r+.25*t.r)) { free_=false; break; } } if (!free_) continue;
                double roll=d.roll()*all; std::size_t i=of[0]; for (auto q:of) { i=q; roll-=species[q].share; if (roll<0) break; } const double far=std::hypot(x-eye.x,y-eye.z), off=std::fabs(std::remainder(std::atan2(x-eye.x,y-eye.z)-aim,2*kPi)), wide=species[i].wideM*.5*size0, own=species[i].tallM*size0; if (z>=Storey::floor && wide>r) { bool room=true; for (const auto& t:taken) if (t.storey>=int(Storey::floor) && std::hypot(t.x-x,t.z-y)<wide*1.6+t.r) { room=false; break; } if (!room || d.luck(species[i].genome.wood.present ? .2 : .75)) continue; }
                // Nothing grows into the lens, and what is taller than the eye leaves a way to look through.
                if (far<(own>9 ? 5.5 : own>1.2 ? wide+1.4 : .8+wide) || (off<.10 && far<10 && own>1.4)) continue; const Model& m=models[i]; const int copy=d.pick(int(m.variants.size())), level=fromAbove ? (own>9 ? near ? 0 : std::max(std::fabs(x),std::fabs(y))<75 ? 1 : 2 : 2) : near && far<(own>9 ? 22 : own>1.2 ? 15 : 7) ? 0 : near || far<38 ? 1 : 2; scene.add(m.variants[std::size_t(copy)],m,level,{x,0,y},d.in(0,2*kPi),size0*d.in(.78,1.12)); taken.push_back({x,y,z>=Storey::floor ? std::max(r,wide*.9) : r,int(z)}); ++done; (size0==1 && (z<=Storey::shrub || z==Storey::climber) ? plants : herbs)++; } };
        put(Storey::emergent,1,9,14,true); put(Storey::roof,4,11,20,true); put(Storey::middle,8,4.8,20,true); put(Storey::climber,3,3,18,true); put(Storey::understorey,30,1.6,20,true); put(Storey::shrub,8,1.8,20,true); put(Storey::understorey,80,.8,20,true,0,.36); put(Storey::shrub,16,1,20,true,0,.4); put(Storey::floor,240,.45,20,true); put(Storey::guest,14,.8,18,true);
        const int inner=plants, low=herbs; put(Storey::emergent,14,28,130,false,22); put(Storey::roof,fromAbove ? 520 : 240,12,fromAbove ? 210 : 130,false,21); put(Storey::middle,260,5.5,110,false,21); put(Storey::understorey,90,2.4,42,false,20); plants=inner; herbs=low;
        scene.litter=true; scene.sun=unit(F3{.75f,.72f,.30f});  scene.soil={.085,.06,.04}; scene.build();
    }
    std::vector<std::uint8_t> inside(int w, int h, int rays, int threads) { scene.gain=0; scene.haze=230; scene.mist={.215f,.25f,.195f}; scene.bounces=0; scene.near=9; scene.deep={.075f,.088f,.055f}; scene.vault={.21f,.24f,.18f}; return scene.shoot(w,h,eye,look,62,rays,threads); }
    std::vector<std::uint8_t> above(int w, int h, int rays, int threads) { scene.gain=0; scene.key=.13f; scene.haze=800; scene.mist={.42f,.52f,.58f}; scene.bounces=0; scene.near=0; scene.deep={.05f,.075f,.03f}; return scene.shoot(w,h,{14,86,84},{0,17,-2},42,rays,threads); }
};
}
