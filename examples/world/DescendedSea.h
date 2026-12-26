#pragma once
// Those of the grown bodies (Descended.h) that live in the water, in the words of life::Computed (SeaKinds.h) and as models of the under-water layer (Undersea.h).
// They are of the same kin as the beasts of the land of their planet and swim by the same reckoned movements, joint by joint: way 17 of the layer. Nothing here knows a plan.
//
// Their .bin is that of tools/blender/sea.py with the number of levels + 256 in front, and behind the levels: uint32 joints, keys; float32 seconds of a beat; kind, size and
// strength of the hide (Hide.h); iris, pupil; for every key every joint: a turn and a way in metres; for every point of every level four floats, whole part a joint, the rest its weight.
#include "Descended.h"
#include "Hide.h"
#include "../../src/SeaCreature.h"

namespace genesis::world::made {
inline constexpr double kPi2=6.283185307179586;

/// What is seen of it and how it lives, in words the page has in all its languages.
inline std::vector<const char*> watery(const Lineage::Kind& k) {
    std::vector<const char*> n; const auto say=[&](std::initializer_list<const char*> w) { n.insert(n.end(),w); }; const bool deep=k.place.depth>500, bed=k.place.realm==aiverse::genesis::soma::Realm::bed; const double L=k.body.length;
    if (k.body.mass>1500) say({"Морской великан","Громада моря"}); if (k.hunts) say({"Стремглав","Длиннозуб"}); if (L>7*k.body.height && L>.3) say({"Лентохвост","Водяной змей","Вьюнец"}); if (deep) say({"Глубинный бродяга","Полуночник моря"}); if (bed) say({"Донный увалень"}); if (L<.4) say({"Стайник","Блёстка","Серебрянка"}); say({"Стремглав","Плоскобок","Лентохвост"}); return n;
}

/// One line for each, as waters() of SeaMade.h writes them.
inline std::string waters(const std::string& id, const Lineage& l) {
    std::string text; int n=0; char t[400]; std::set<std::string> taken; const bool locked=l.in.planet.env.locked;
    for (const auto& k:l.wet) {
        const auto& b=k.body; const double L=b.length, kg=b.mass; const bool bed=k.place.realm==aiverse::genesis::soma::Realm::bed, deep=k.place.depth>500;
        // GIVEN(schools): the small keep together, the large go alone; how many are looked at at once, not how many there are.
        const int count=kg<.02 ? 26 : kg<2 ? 12 : kg<60 ? 5 : 2, way=!k.swims ? 3 : count>8 && !bed ? 1 : bed ? 0 : 2; const double from=deep ? 200 : bed ? 1 : 2, to=deep ? 6000 : bed ? 90 : 220, low=bed ? std::max(.15,b.height*.6) : 1.5+L, high=bed ? low+2+3*L : 9e3;
        std::snprintf(t,sizeof t,"kind sea:%s:%d 17 %.4g 1 %d %.4g %d %.5g %.5g %.5g %.5g %.4g 0|",id.c_str(),n++,kPi2/k.beat,way,k.speed,count,from,to,low,high,L);
        text+=t+named(watery(k),deep ? 9 : 8,l.in.seed+std::uint64_t(n)*6151,taken)+"|Его тело никто не рисовал: оно выросло из генов, а такие гены остались потому, что с ними выживало больше детей.|0|";
        // Belts of warmth, half, a third and the rest of the globe from its middle (descent::world()).
        const double a=k.place.belt==0 ? 0 : k.place.belt==1 ? 30 : 58, z=k.place.belt==0 ? 30 : k.place.belt==1 ? 58 : 90; if (!locked) { if (a==0) std::snprintf(t,sizeof t,"%.0f %.0f -180 180",-z,z); else std::snprintf(t,sizeof t,"%.0f %.0f -180 180,%.0f %.0f -180 180",-z,-a,a,z); text+=t; }
        text+="|"+std::to_string(kg>1500 ? 3 : L>7*b.height && L>.3 ? 6 : k.hunts ? 2 : deep ? 12 : bed ? 14 : L<.4 ? 0 : 1)+"\n"; }
    return text;
}

/// A grown body as that layer takes it: nose at +x, the middle of its box at 0, four levels.
inline aiverse::genesis::waters::Model swimmer(const G::Form& form, int size, G::Made m, const std::vector<std::size_t>& skins) {      // skins: how many sheets of every copy are the body itself, what follows is cloth and gear with a colour of its own
    using aiverse::genesis::creature::V; using aiverse::genesis::creature::Q; constexpr int K=aiverse::genesis::creature::kKeys;
    aiverse::genesis::waters::Model o; std::vector<float> high; const auto skin=G::paint(m,form,size,&high); const auto& b=m.body; o.width=o.height=size;
    V lo{1e9,1e9,1e9}, hi{-1e9,-1e9,-1e9}; for (const auto& s:b.copies[0]) for (const auto& p:s.points) { lo={std::min(lo.x,p.p.x),std::min(lo.y,p.p.y),std::min(lo.z,p.p.z)}; hi={std::max(hi.x,p.p.x),std::max(hi.y,p.p.y),std::max(hi.z,p.p.z)}; }
    const V mid=(lo+hi)*.5; double half=0; for (const auto& c:b.copies) for (const auto& s:c) for (const auto& p:s.points) { const V d=p.p-mid; half=std::max({half,std::fabs(d.x),std::fabs(d.y),std::fabs(d.z)}); } half*=1.0001; o.half=half;
    const auto turned=[](Q q, V v) { const V a{q.x,q.y,q.z}; return v+cross(a,cross(a,v)+v*q.w)*2; };
    const auto there=[](V v) { return V{v.z,v.y,-v.x}; };      // the land looks along z, the sea along x
    auto& out=o.bin; const auto put=[&](const auto& x) { const auto* q=reinterpret_cast<const std::uint8_t*>(&x); out.insert(out.end(),q,q+sizeof x); }; const auto s16=[](double v) { return std::int16_t(std::lround(std::clamp(v,-1.,1.)*32767)); }; const auto s8=[](double v) { return std::int8_t(std::lround(std::clamp(v,-1.,1.)*127)); }; const auto u16=[](double v) { return std::uint16_t(std::lround(std::clamp(v,0.,1.)*65535)); };
    struct Level { std::vector<const aiverse::genesis::creature::Point*> points; std::vector<const aiverse::genesis::creature::Sheet*> of; std::vector<std::uint16_t> faces; std::size_t worn=0; }; std::vector<Level> all;
    for (const auto& c:b.copies) { Level l; const std::size_t own=all.size()<skins.size() ? skins[all.size()] : c.size(); l.worn=std::size_t(-1); for (const auto& s:c) { if (std::size_t(&s-c.data())==own) l.worn=l.points.size(); std::vector<int> to(s.points.size(),-1); std::vector<std::array<int,3>> f=s.faces; if (f.empty()) for (int i=0;i+1<s.rows;++i) for (int j=0;j+1<s.cols;++j) { const int q=i*s.cols+j, w=q+s.cols; f.push_back({q,w,q+1}); f.push_back({q+1,w,w+1}); }
            for (const auto& t:f) for (int i:t) { auto& q=to[std::size_t(i)]; if (q<0) { q=int(l.points.size()); l.points.push_back(&s.points[std::size_t(i)]); l.of.push_back(&s); } l.faces.push_back(std::uint16_t(q)); } } if (l.points.size()>65535) break; all.push_back(std::move(l)); }
    put(std::uint32_t(all.size()+256)); for (const auto& l:all) { put(std::uint32_t(l.points.size())); put(std::uint32_t(l.faces.size())); put(float(half)); }
    for (const auto& l:all) { for (std::size_t i=0;i<l.points.size();++i) { const auto& p=*l.points[i]; const auto& s=*l.of[i]; const V at=there(p.p-mid)*(1/half), n=there(p.n); const bool eye=s.what==4; for (double v:{at.x,at.y,at.z}) put(s16(v)); const bool worn=i>=l.worn; const auto dye=[&](double v, int most) { return int(std::lround(std::sqrt(std::clamp(v,0.,1.))*most)); }; put(std::uint16_t(worn ? dye(p.tint.x,31)<<11|dye(p.tint.y,63)<<5|dye(p.tint.z,31) : 0)); for (double v:{n.x,n.y,n.z}) put(s8(v)); put(std::uint8_t(worn ? 12 : eye ? 8 : s.what==1 ? 6 : 0));
            const double x=(double(p.v)-4*std::floor(double(p.v)/4+.5))*(s.side.z<0 ? -1 : 1), y=double(p.u)-4*std::floor(double(p.u)/4+.5); put(u16(eye ? x*.5+.5 : (s.x+double(p.v)*s.w)/size)); put(u16(eye ? y*.5+.5 : (s.y+double(p.u)*s.h)/size)); }      // over the place on an eye the land packs its lids and pupil, in fours; the layer counts that place from the nose
        for (auto f:l.faces) put(f); while (out.size()%4) out.push_back(0); }
    // How it moves: every joint as a whole at every key.
    // Who needs a minute and more for one beat stands still to the eye, and only breathes.
    const aiverse::genesis::creature::Clip* clip=nullptr; for (const char* name:{"Swim","Walk","Idle"}) if (!clip) for (const auto& c:b.clips) if (c.name==name && c.seconds<60) { clip=&c; break; } const auto& g=b.genome; const std::size_t J=b.bones.size();
    using C2=aiverse::genesis::creature::Cover; const Hide hide=g.cover==C2::scales ? Hide{Hide::scales,float(std::clamp(b.length*.010,.0012,.0160)),.4f} : g.cover==C2::chitin ? Hide{Hide::shell,float(std::clamp(b.length*.010,.0010,.0050)),.8f} : Hide{Hide::skin,float(std::clamp(b.length*.006,.0010,.0160)),.5f};
    const V iris=aiverse::genesis::creature::irisOf(g); put(std::uint32_t(J)); put(std::uint32_t(K)); for (double v:{clip ? clip->seconds : 1.,double(hide.kind),double(hide.size),double(hide.much),iris.x,iris.y,iris.z,double(int(aiverse::genesis::creature::pupilOf(g)))}) put(float(v));
    std::vector<Q> turn(J); std::vector<V> at(J); for (int k=0;k<K;++k) for (std::size_t j=0;j<J;++j) { const auto& q=b.bones[j]; const auto key=std::size_t(k); const Q own=clip ? clip->turns[j][key] : Q{}; const V off=q.parent<0 ? q.at+(clip ? clip->root[key] : V{}) : q.at-b.bones[std::size_t(q.parent)].at;
        if (q.parent<0) { turn[j]=own; at[j]=off; } else { const auto up=std::size_t(q.parent); turn[j]=turn[up]*own; at[j]=at[up]+turned(turn[up],off); }
        const V way=there(at[j]-turned(turn[j],q.at-mid)-mid); for (double v:{turn[j].z,turn[j].y,-turn[j].x,turn[j].w,way.x,way.y,way.z,0.}) put(float(v)); }
    for (const auto& l:all) for (const auto* p:l.points) for (int k=0;k<4;++k) put(float(p->joint[k])+std::min(std::max(p->weight[k],0.f),.996f));
    // The pictures: reflectance under a root with the gloss, and the height of the skin with what light comes through.
    o.colour.resize(std::size_t(size)*std::size_t(size)*4); o.relief.assign(o.colour.size(),255); std::vector<float> sorted; for (float h:high) if (h!=0) sorted.push_back(h); double low=0, deep=0; if (sorted.size()>100) { const auto nth=[&](double q) { const auto i=sorted.begin()+std::ptrdiff_t(q*double(sorted.size()-1)); std::nth_element(sorted.begin(),i,sorted.end()); return double(*i); }; low=nth(.004); deep=nth(.996)-low; }
    const auto linear=[](std::uint8_t v) { const double c=v/255.; return c<=.04045 ? c/12.92 : std::pow((c+.055)/1.055,2.4); };
    for (std::size_t i=0;i<high.size();++i) { const double shade=.55+.45*skin.orm[i*4]/255.; for (std::size_t c=0;c<3;++c) { o.colour[i*4+c]=std::uint8_t(std::sqrt(std::clamp(linear(skin.colour[i*4+c])*shade,0.,1.))*255+.5); o.relief[i*4+c]=std::uint8_t(deep>0 ? std::clamp((high[i]-low)/deep,0.,1.)*255+.5 : 128); } o.colour[i*4+3]=std::uint8_t(std::clamp(1.12-skin.orm[i*4+1]/255.,.12,.9)*255); }
    for (const auto& s:b.copies[0]) if (s.what==1) for (int y=std::max(0,int(s.y)-2);y<std::min(size,int(s.y+s.h)+2);++y) for (int x=std::max(0,int(s.x)-2);x<std::min(size,int(s.x+s.w)+2);++x) o.relief[std::size_t(y*size+x)*4+3]=std::uint8_t((1-.7*.6)*255);      // light comes through a sail
    put(float(deep*.55)); return o;      // the light under water comes from one side and the hide of the layer lies over it: the full height would look like bark
}
inline bool dweller(const Lineage& l, int kind, bool lean, aiverse::genesis::waters::Model& out) {
    if (kind<0 || kind>=int(l.wet.size())) return false; const auto& k=l.wet[std::size_t(kind)]; const auto form=G::form(k.body,l.world); const int size=(k.body.length>.5 ? 1024 : 512)/(lean ? 2 : 1); std::vector<std::size_t> skins; auto m=clad(l,k,form,size,&skins); out=swimmer(form,size,std::move(m),skins); return true;
}
} // namespace genesis::world::made
