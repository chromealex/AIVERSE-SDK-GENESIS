#pragma once
// Microbes in close-up: a cut piece of a microbial mat (millimetres) and its cells (micrometres). No single mesh of a microbe
// says anything at the scale of the other cards. What it rests on: the layers and sizes are those of Earth's mats
// (light-harvesting cells on top, purple sulphur bacteria below, black iron sulphide under them; filaments 4-6 um wide, rods
// 1-3 um), the colours come from the planet's star (`look` of the species, microbes() in src/ExoplanetReply.h). Life in rock or
// under ice has no light: colourless rods and spheres in slime on mineral grains. The page says that this is a drawing.
#include "Shapes.h"
#include <string>

namespace genesis::stage {
struct Palette { bool dark=false; std::uint32_t top[2]{}, layers[3]{}, cells[3]{}, rods[2]{}, slime=0xd6dccb; };
inline Palette paletteOf(const std::string& look) {
    const auto has=[&](const char* w) { return look.find(w)!=std::string::npos; };
    if (has("colourless")) return {.dark=true,.cells={0xd9d2bd,0xc7ccc4,0xe4dcc8},.slime=0xcfd6cf};
    if (has("near-black")) return {.top={0x2b1a30,0x1b1420},.layers={0x3a1d45,0x5c2a5e,0x7a3a5e},.cells={0x55306a,0x3d2450,0x6d3b6b},.rods={0xa4466f,0x8d3a66}};
    if (has("red-brown")) return {.top={0x6d3325,0x4a2320},.layers={0x5e2a2a,0x6d2f49,0x824466},.cells={0x8a4030,0x6e2f2c,0x9a5638},.rods={0xa4486f,0x8a3b62}};
    return {.top={0x8d7430,0x3f6b3f},.layers={0x2f6f55,0x2a5b52,0x94506f},.cells={0x3f8f62,0x2f7a5f,0x6ea04a},.rods={0xb0527c,0x96436c}};
}
inline float3 mixed(float3 a, float3 b, float t) { return a+(b-a)*t; }
inline float3 toned(float3 c, float k) { return {std::max(c.x*k,0.f),std::max(c.y*k,0.f),std::max(c.z*k,0.f)}; }
/// Towards the sun of a close-up.
inline const float3 kSun=normalize({-.5f,1.3f,.9f});
inline quat tumbled(Dice& r) { const float a=r()*6, b=r()*6, c=r()*6; return quat::axisAngle({1,0,0},a)*quat::axisAngle({0,1,0},b)*quat::axisAngle({0,0,1},c); }

/// A block 10 x 10 mm, 5 mm deep. fine: 1 on a computer, less on a phone.
inline std::unique_ptr<aiverse::render::Model> mat(const Palette& pal, float fine) {
    Dice r{7}; const Noise n(3); constexpr float S=10, D=5; Heap heap;
    const auto top=[&](float x, float z) { return .42f*n(x*.32f,z*.32f,5)+.13f*n(x*1.3f,z*1.3f,1)+.035f*n(x*5,z*5,2); };
    const int skin=heap.pile(.42f), cut=heap.pile(.55f), sand=heap.pile(.42f), felt=heap.pile(.4f), foam=heap.pile(.05f,{.83f,.92f,.88f,.32f}); if (fine==1) heap.rough(sand);
    std::vector<float3> c; const float3 a=lit(pal.top[0]), b=lit(pal.top[1]); Shape s; const int N=int(170*std::sqrt(fine));
    s.grid(N,N,[&](float u, float v, float3& p, float3& m) { const float x=(u-.5f)*S, z=(v-.5f)*S; p={x,top(x,z),z}; m={0,1,0}; c.push_back(toned(mixed(a,b,smooth(-.35f,.35f,n(x*.8f,z*.8f,9)+.35f*n(x*6,z*6,4))),.85f+.3f*n(x*9,z*9,8))); });
    s.face(); s.normals(); heap.add(skin,s,{},{0,0,0,1},{1,1,1},{},&c);
    // Cut faces: the layers, by depth, on wavy borders. Their last one is sand.
    const std::pair<float,float3> L[6]{{.28f,lit(pal.top[0])},{.95f,lit(pal.layers[0])},{1.35f,lit(pal.layers[1])},{1.95f,lit(pal.layers[2])},{3.1f,lit(0x17150f)},{9,lit(0x8f7f63)}};
    const auto at=[&](float x, float z, float d) { const float w=.22f*n(x*.9f,z*.9f,d*.4f+20)+.07f*n(x*4,z*4,d*3); int k=0; while (k<5 && d+w>L[k].first) ++k;
        const float f=k ? smooth(0,.13f,d+w-L[k-1].first) : 1, lam=.5f+.5f*std::sin(d*42+5*n(x*1.4f,z*1.4f,d)); return toned(mixed(L[std::max(k-1,0)].second,L[k].second,f),.78f+.22f*lam+.35f*n(x*7,z*7,d*14)); };
    for (int side=0;side<4;++side) { Shape f; c.clear(); const float3 out=side==0 ? float3{0,0,1} : side==1 ? float3{1,0,0} : side==2 ? float3{0,0,-1} : float3{-1,0,0};
        f.grid(int(220*std::sqrt(fine)),int(130*std::sqrt(fine)),[&](float q, float v, float3& p, float3& m) { const float u=(q-.5f)*S, d=v*D, x=side==0 ? u : side==1 ? S/2 : side==2 ? -u : -S/2, z=side==0 ? S/2 : side==1 ? -u : side==2 ? -S/2 : u;
            const float h=d<.02f ? 0 : .07f*n(u*3,d*7,float(side*9))+.03f*n(u*10,d*16,float(side)); c.push_back(at(x,z,d)); p=float3{x,top(x,z)*(1-d/D)-d,z}+out*(h*smooth(0,.3f,S/2-std::fabs(u))); m=out; });
        f.face(); f.normals(); heap.add(cut,f,{},{0,0,0,1},{1,1,1},{},&c); }
    // Sand below, sticking out of the cut.
    Shape stone=ball(fine<1 ? 6 : 12,fine<1 ? 4 : 8); for (auto& p:stone.pos) p=p*(1+.28f*n(p.x*1.2f,p.y*1.2f,p.z*1.2f+40)); stone.normals();
    for (int i=0;i<int(1500*fine);++i) { const float u=(r()-.5f)*S, d=2.9f+2.05f*std::pow(r(),.75f), k=.05f+.13f*r()*r(); static constexpr std::uint32_t tone[4]{0xb9a27a,0x8c7a5c,0xd6c8a8,0x6f6455};
        const float3 p=i%2 ? float3{u,-d,S/2+.03f} : float3{S/2+.03f,-d,u}; const quat q=tumbled(r); const float flat=k*(.7f+.4f*r()); heap.add(sand,stone,p,q,{k,flat,k},vary(tone[i%4],r,.15f)); }
    // Filaments that glide up to the light: a felt on the surface.
    for (int k=0;k<7;++k) { Way w; float x=0, z=0; for (int i=0;i<6;++i) { w.p.push_back({x,.018f+.03f*std::sin(float(i)/5*3.14159f*float(1+k%3))+(k==6 ? .05f*float(i) : 0),z}); x+=.12f+.05f*r(); z+=(r()-.5f)*.16f; }
        const Shape t=tube(w,fine<1 ? 3 : 6,fine<1 ? .0075f : .0055f,3); for (int i=0;i<int((k==6 ? 260 : 1500)*fine);++i) { const float X=(r()-.5f)*S*.985f, Z=(r()-.5f)*S*.985f, g=.6f+.8f*r(); const quat q=quat::axisAngle({0,1,0},r()*6.283f); const float h=g*(.5f+r()); heap.add(felt,t,{X,top(X,Z)-.02f,Z},q,{g,h,g},vary(pal.cells[i%3],r,.2f)); } }
    // Oxygen that the top layer makes stays in it as bubbles.
    const Shape drop=ball(fine<1 ? 12 : 20,fine<1 ? 7 : 12); for (int i=0;i<46;++i) { const float X=(r()-.5f)*S*.9f, Z=(r()-.5f)*S*.9f, k=.05f+.19f*r()*r(); heap.add(foam,drop,{X,top(X,Z)+k*.55f,Z},{0,0,0,1},{k,k,k}); }
    if (fine<1) heap.shade(kSun,.05f,.5f);
    return heap.model("mat");
}

/// The same mat 200 times closer, or cells on a mineral grain. Micrometres.
inline std::unique_ptr<aiverse::render::Model> cells(const Palette& pal, float fine) {
    Dice r{21}; const Noise n(11); Heap heap; struct Tie { float3 at; }; std::vector<float3> ties; const int round=fine<1 ? 12 : 18;
    const float3 slime=lit(pal.slime); const int thread=heap.pile(.3f,{slime.x,slime.y,slime.z,.45f},slime*.12f);
    if (pal.dark) {
        const int rock=heap.pile(.5f), rods=heap.pile(.36f), balls=heap.pile(.32f); if (fine==1) for (const int k:{rock,rods,balls}) heap.rough(k); const auto skin=[&](float3 d) { return 1+.2f*n(d.x*1.5f,d.y*1.5f,d.z*1.5f+3)+.05f*n(d.x*6,d.y*6,d.z*6); };
        std::vector<float3> c; Shape g=ball(fine<1 ? 120 : 280,fine<1 ? 72 : 170); for (auto& p:g.pos) { const float3 d=p; c.push_back(toned(mixed(lit(0x5d6460),lit(0x8a5a3c),smooth(0,.4f,n(d.x*3,d.y*3,d.z*3+9))),.8f+.5f*n(d.x*14,d.y*14,d.z*14))); p=d*(17*skin(d)); } g.normals(); heap.add(rock,g,{0,-10,0},{0,0,0,1},{1,1,1},{},&c,{9,5});
        const Shape rod=capsule(.42f,1.7f,round,fine<1 ? 7 : 12), one=ball(round,fine<1 ? 6 : 10);
        for (int i=0;i<620;++i) { Dice cl{std::uint32_t(500+i%23)}; const float cx=cl()*2-1, cy=.15f+cl()*.9f, cz=cl()*2-.7f; float3 d=normalize(float3{cx,cy,cz}); { const float x=(r()-.5f)*.55f, y=(r()-.5f)*.55f, z=(r()-.5f)*.55f; d=normalize(d+float3{x,y,z}); }
            const float h=17*skin(d)+.45f+.9f*r()*r(); float3 p=d*h; p.y-=10;
            if (i%4) { const float x=r()-.5f, y=r()-.5f, z=r()-.5f; float3 t=normalize(cross(float3{x,y,z},d)); t=normalize(t+d*(.25f*(r()-.3f))); const float w=.9f+.3f*r(), l=.8f+.6f*r(); heap.add(rods,rod,p,upTo(t),{w,l,w},vary(pal.cells[i%3],r,.1f),nullptr,{3,1}); }
            else { const float k=.45f+.25f*r(); heap.add(balls,one,p,{0,0,0,1},{k,k,k},vary(pal.cells[(i>>2)%3],r,.1f),nullptr,{2,1}); }
            if (i%5==0) ties.push_back(p); }
    } else {
        // Filaments: chains of cells, a wall between each pair; some in a clear sheath.
        const int chain=heap.pile(.4f), rods=heap.pile(.42f), sulphur=heap.pile(.2f), sheath=heap.pile(.15f,{.74f,.82f,.72f,.14f}); if (fine==1) for (const int k:{chain,rods}) heap.rough(k);
        const std::vector<float2> line=fine<1 ? std::vector<float2>{{0,-.5f},{.86f,-.5f},{1,-.28f},{1,.28f},{.86f,.5f},{0,.5f}} : std::vector<float2>{{0,-.5f},{.82f,-.5f},{.97f,-.4f},{1,-.25f},{1,.25f},{.97f,.4f},{.82f,.5f},{0,.5f}};
        const int last=int(line.size())-1; const Shape disc=turned(fine<1 ? 16 : 22,last,[&](float v) { const float x=v*float(last); const auto i=std::size_t(std::min(int(x),last-1)); const float f=x-float(i); return float2{line[i].x+(line[i+1].x-line[i].x)*f,line[i].y+(line[i+1].y-line[i].y)*f}; });
        for (int k=0;k<17;++k) { const float w=1.9f+1.1f*r(), y=-9+float(k)*1.05f, a=(r()-.5f)*1.5f+(k%5==0 ? 1.5f : 0); Way way; const float K=float(k);
            for (int i=0;i<7;++i) { const float s=float(i-3)*13, I=float(i); way.p.push_back({std::cos(a)*s+12*n(I*.7f,K*3,1)+(r()-.5f)*6,y+n(I*.8f,K*5,2)*5,std::sin(a)*s+n(I*.7f,K*3,7)*11+(float(k%4)-1.5f)*5}); }
            const float len=way.length(), step=w*.82f; const int count=int(len/step); std::vector<float> where; { float gone=0; float3 from=way.at(0); int want=0; for (int i=1;i<=2000 && want<count;++i) { const float3 to=way.at(float(i)/2000); gone+=aiverse::render::length(to-from); from=to; while (want<count && gone>=(float(want)+.5f)*len/float(count)) { where.push_back(float(i)/2000); ++want; } } }
            for (int i=0;i<int(where.size());++i) { const float u=where[std::size_t(i)], e=std::min(1.f,.55f+.25f*float(std::min(i,count-1-i))); heap.add(chain,disc,way.at(u),upTo(way.along(u)),{w*e,step*.985f,w*e},vary(pal.cells[k%3],r,.09f),nullptr,{5,1}); }
            if (k%3==0) heap.add(sheath,tube(way,fine<1 ? 40 : 140,w*1.32f,round)); for (int i=0;i<5;++i) ties.push_back(way.at(r())); }
        // Purple sulphur bacteria: rods with bright sulphur grains inside the wall.
        const Shape rod=capsule(.9f,1.7f,round,fine<1 ? 9 : 14), grain=ball(fine<1 ? 5 : 8,fine<1 ? 3 : 6);
        for (int i=0;i<150;++i) { Dice c{std::uint32_t(900+i%11)}; const float cx=c(), cy=c(), cz=c(), x=r(), y=r(), z=r(); const float3 p{(cx-.5f)*54+(x-.5f)*11,(cy-.5f)*17+(y-.5f)*7,(cz-.5f)*40+6+(z-.5f)*11}; const float a=r()-.5f, b=(r()-.5f)*.7f, d=r()-.5f; const quat q=upTo(normalize(float3{a,b,d})); const float k=.8f+.4f*r(); heap.add(rods,rod,p,q,{k,k,k},vary(pal.rods[i%2],r,.12f),nullptr,{3,1});
            for (int j=0;j<4;++j) { const float u=r()*6.283f, h=(r()-.5f)*1.5f, o=.13f+.1f*r(); heap.add(sulphur,grain,p+q.rotate({.86f*std::cos(u),h,.86f*std::sin(u)})*k,{0,0,0,1},{o,o,o},lit(0xfff3b8)); } }
    }
    // Threads of slime (polysaccharides) that hold the mat together.
    for (std::size_t i=0;i<ties.size();++i) { const float3 a=ties[i]; const float3* b=nullptr; float d=1e9f; for (std::size_t j=0;j<ties.size();++j) { const float e=aiverse::render::length(a-ties[j]); if (j!=i && e>2.5f && e<d && (i*7+j)%3) { d=e; b=&ties[j]; } }
        if (!b || d>16) continue; const float x=(r()-.5f)*2, y=(r()-.5f)*2+(pal.dark ? 1.6f : 0), z=(r()-.5f)*2; const float3 m=mixed(a,*b,.5f)+float3{x,y,z}; heap.add(thread,tube(Way{{a,m,*b}},fine<1 ? 9 : 14,.05f+.09f*r(),fine<1 ? 4 : 6)); }
    if (fine<1) heap.shade(kSun,.2f,.45f);
    return heap.model("cells");
}
} // namespace genesis::stage
