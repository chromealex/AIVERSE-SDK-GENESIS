// The leaves of the engine's Terra for the closest look: what every card of a tree shows, as leaves and stems with their
// true places. Forest.h grows them from it beside the eye (Closeup.h), so a leaf has as many vertices as it needs.
//
//   clang++ -std=c++20 -O2 -I$AIVERSE_ROOT tools/plants/near.cpp -o near && ./near OUT [SPECIES...]      # AIVERSE with TerraWeaveCardSprig.h
//   python3 tools/plants/pack.py --near OUT examples/atlas/plants                                       # puts OUT/KIND.near behind the meshes in KIND.bin
//
// KIND.near, little endian: "NEAR", 16 floats of the leaf (kHead), 128 x uint16 half the width of the leaf / 65535 of its
// widest, then for each of the four pictures of the atlas: uint32 blades, uint32 stems, blades of 18 bytes (place int16x3
// / 16384 of the card, stem at the middle of its bottom edge; along, face int8x3; size / 100; four numbers of its shape; one of its look),
// stems of 24 (from, to int16x3; directions there int8x3 twice; radii uint16, 1e-5 of the card; 1 thorn; 0).
#include "engine/world/TerraWeaveCardSprig.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>
using namespace aiverse::terraweave;
using V=SprigVec;

int main(int argc, char** argv) {
    if (argc<2) { std::fprintf(stderr,"near OUT [SPECIES...]\n"); return 2; }
    const std::map<std::string,std::string> renamed{{"palm","cocos"}};      // as the site calls it
    std::vector<const ArborSpecies*> list; if (argc<3) for (const auto& s:arborSpecies()) list.push_back(&s);
    for (int i=2;i<argc;++i) { if (const auto* s=findArborSpecies(argv[i])) list.push_back(s); else { std::fprintf(stderr,"no species %s\n",argv[i]); return 2; } }
    for (const auto* one:list) {
        const ArborSpecies& s=*one; const std::string name(s.name);
        const float card=cardSprigCm(s,98); std::string out; const auto put=[&](const auto& v) { out.append(reinterpret_cast<const char*>(&v),sizeof v); };
        const auto word=[&](float v) { put(std::int16_t(std::lround(std::clamp(v,-1.99f,1.99f)*16384))); }; const auto place=[&](V p) { word(p.x/card); word(p.y/card); word(p.z/card); };
        const auto byte=[&](float v) { put(std::uint8_t(std::lround(std::clamp(v,0.f,255.f)))); }; const auto way=[&](V d) { d=arbor_detail::normalize(d); for (const float v:{d.x,d.y,d.z}) put(std::int8_t(std::lround(v*127))); };
        const LeafForm f=cardSprig(s,98).form; const bool feather=f.kind==LeafKind::Bipinnate, blade=f.kind==LeafKind::Blade; const bool green=cardSprig(s,98).greenStems;
        // A strip of a feathered leaf is one pinna of unit length: Closeup.h cuts its leaflets out.
        const float head[16]={card,feather ? 1.f : f.lengthCm,feather ? .42f : f.widthCm,feather ? 0.f : f.petioleCm,float(f.veins),f.veinRise,float(f.kind),float(f.hand),f.hair,f.gloss,f.curl,blade ? -f.fold : f.fold,green ? 1.f : 0.f,feather ? float(f.leaflets) : float(f.toothCount),f.teeth,f.lobes ? 1.f : 0.f};
        out="NEAR"; put(head);
        LeafForm smooth=f; smooth.toothCount=0;                             // teeth are cut in the shader
        for (int i=0;i<128;++i) { const float t=float(i)/127; float w=feather ? .5f : leafHalfWidth(smooth,t);
            if (blade) w=std::max(w,.5f*.34f*(1-leaf_detail::smooth(.0f,.12f,t)));     // a leaflet of a palm sits on the stalk with a thick foot
            put(std::uint16_t(std::lround(std::clamp(w*2,0.f,1.f)*65535))); }
        std::size_t leaves=0, stems=0;
        for (std::uint64_t k=0;k<4;++k) {
            const LeafSprig sprig=cardSprig(s,98+k); std::string b, w; std::uint32_t nb=0, nw=0; std::swap(out,b);
            const auto tube=[&](V p, V q, V dp, V dq, float r0, float r1, bool thorn) { place(p); place(q); way(dp); way(dq); put(std::uint16_t(std::lround(std::min(r0/card*1e5f,65535.f)))); put(std::uint16_t(std::lround(std::min(r1/card*1e5f,65535.f)))); put(std::uint8_t(thorn)); put(std::uint8_t(0)); ++nw; };
            const auto leaf=[&](V at, V along, V up, float size, std::uint64_t seed) { place(at); way(along); way(up); byte(size*100); for (int i:{1,2,4,5}) byte(leaf_detail::hash(i,1,seed)*255); byte(leaf_detail::hash(9,1,seed)*255); ++nb; };
            std::string stemBytes;
            for (const auto& b:sprig.blades) {
                using namespace sprig_detail; const V y=normalize(b.along), z=flat(b.up,y), x=cross(y,z); const auto at=[&](V p) { return b.base+(x*p.x+y*p.y+z*p.z)*b.scale; };
                if (!feather) {
                    leaf(b.base,y,z,b.scale,b.seed);
                    std::swap(out,stemBytes);
                    if (f.petioleCm>.1f && f.kind!=LeafKind::Needle) tube(b.base,at({0,f.petioleCm+f.lengthCm*.02f,0}),y,y,f.lengthCm*.009f*b.scale,f.lengthCm*.007f*b.scale,false);
                    if (blade && f.lengthCm>50) tube(b.base-y*.6f,at({0,1.9f,.05f}),y,y,.62f*b.scale,.20f*b.scale,false);
                    std::swap(out,stemBytes); continue;
                }
                Rng g{b.seed}; const float droop=f.curl*g.range(.4f,1.4f); const auto rachis=[&](float t) { return V{0,f.lengthCm*t*(1-.15f*droop*t),-f.lengthCm*droop*t*t}; };
                std::swap(out,stemBytes); for (int i=0;i<3;++i) tube(at(rachis(i/3.f)),at(rachis((i+1)/3.f)),at(rachis(i/3.f+.05f))-at(rachis(i/3.f)),at(rachis((i+1)/3.f))-at(rachis((i+1)/3.f-.05f)),.035f*b.scale,.028f*b.scale,false); std::swap(out,stemBytes);
                for (int i=0;i<f.pinnae;++i) for (int hand:{-1,1}) {
                    const float t=(float(i)+.9f)/float(f.pinnae), reach=f.widthCm*.5f*(.62f+.38f*std::sin(3.14f*std::min(1.f,.25f+.7f*t)))*g.range(.9f,1.1f);
                    const V from=rachis(t), dir=normalize(V{float(hand),.42f+.35f*t,.28f}), tip=from+dir*reach+V{0,0,-reach*.25f};
                    leaf(at(from),at(tip)-at(from),z,std::sqrt(dot(tip-from,tip-from))*1.1f*b.scale,b.seed+std::uint64_t(i*2+(hand+1)/2)*7919);
                }
            }
            std::swap(out,stemBytes);       // the stalk of a palm leaf is in the mesh of the tree
            if (!blade || f.lengthCm<50) for (const auto& t:sprig.stems) for (std::size_t i=0;i+1<t.path.size();++i) {
                const auto dir=[&](std::size_t j) { return t.path[std::min(j+1,t.path.size()-1)]-t.path[j ? j-1 : 0]; }; const auto r=[&](std::size_t j) { const float u=float(j)/float(t.path.size()-1); return (t.r0+(t.r1-t.r0)*u)*(t.thorn ? 1-.9f*u : 1.f); };
                tube(t.path[i],t.path[i+1],dir(i),dir(i+1),r(i),r(i+1),t.thorn);
            }
            std::swap(out,stemBytes); std::swap(out,b); put(nb); put(nw); out+=b; out+=stemBytes; leaves+=nb; stems+=nw;
        }
        const auto as=renamed.find(name); std::ofstream(std::string(argv[1])+"/"+(as==renamed.end() ? name : as->second)+".near",std::ios::binary)<<out;
        std::printf("%s: %zu leaves, %zu stems, %zu KB\n",name.c_str(),leaves,stems,out.size()/1024);
    }
}
