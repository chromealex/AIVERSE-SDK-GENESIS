#pragma once
// Who of the kinds a planet's numbers give can really be met on it. The numbers know climates but no map: a part of the planet (realms() of
// src/Bestiary.h) may lie under the sea, or have no such ground. Here the whole map is looked at, once, by a worker that has it open, and who has
// nowhere to live is left out. So the count a page shows is the count of those who stay.
#include "FaunaTable.h"
#include "SeaKinds.h"
#include "../planet/Wood.h"
#include <set>

namespace genesis::world::census {

struct Living { std::vector<int> land, sea; };      // numbers of the lists that were asked about

/// Whether a kind of the water finds its depth over such a bed.
inline bool swims(const Swimmer& s, const Haunt& e) { const double low=std::min(s.deep.to,e.bed-s.off.from); return low>=std::max(s.deep.from,e.bed-s.off.to) && s.where && s.where(e); }
inline bool sits(const Sitter& s, const Haunt& e) { return e.bed>=s.deep.from && e.bed<=s.deep.to && s.holds({float(-e.bed),1,s.hard ? 1.f : 0.f,1},e)>0; }

/// One count: made from the kinds, fed with kSteps parts of the globe, each some thousandths of a second, so that a worker can hear the page between them.
/// It looks from afar: a patch of some eighty kilometres costs a fiftieth of the same places looked at from near, for no river is laid for it.
class Count {
public:
    static constexpr int kSteps=96;
    static constexpr double kCoarse=40000;          // metres
    /// water: the lines of SeaMade.h.
    Count(std::vector<Fauna::Kind> kinds, const std::string& water) : kinds_(std::move(kinds)), sea_(water), land_(kinds_.size()), swim_(sea_.swim.size()), sit_(sea_.sit.size()) {}
    void step(const planet::Surface& s, int part) {
        const double level=s.sea(); const planet::Tile t{part/16,2,part%4,part/4%4}; const int fine=std::max(faunaLevel(s.radius())-6,3), side=1<<(fine-2);
        for (int i=0;i<24;++i) {
            std::uint32_t h=(std::uint32_t(i)+1)*2654435761u^planet::faunaDice(t); h^=h>>13; h*=0x5bd1e995u; h^=h>>15;      // a grid of 6 by 4, each place shaken inside its square
            const planet::Tile c{t.face,fine,t.x*side+std::min(side-1,int((i%6+double(h&1023)/1024)*side/6)),t.y*side+std::min(side-1,int((i/6+double(h>>10&1023)/1024)*side/4))};
            Vec d=planet::normalize(c.at(.5,.5)); if (const double high=s.height(d,kCoarse);high<=level+4) {
                Haunt e; e.lat=planet::latitude(d); e.lon=planet::longitude(d); e.bed=level-high; if (!(e.bed>1)) continue;
                for (std::size_t k=0;k<swim_.size();++k) if (swim_[k]<2) swim_[k]+=swims(sea_.swim[k],e);
                for (std::size_t k=0;k<sit_.size();++k) if (sit_[k]<2) sit_[k]+=sits(sea_.sit[k],e);
                continue; }
            constexpr int n=8, W=n+3; double heights[W*W]; planet::Cover cover[W*W]; s.fill(c,n,heights,cover); std::fill(met_.begin(),met_.end(),0); met_.resize(kinds_.size());
            for (int y:{0,4,8}) for (int x:{0,4,8}) { const auto& p=cover[(y+1)*W+x+1]; Site q; q.height=float(heights[(y+1)*W+x+1]); if (q.height<=level+4) continue;
                d=planet::normalize(c.at(x/8.,y/8.)); q.dry=1; q.warm=float(s.warmth(d)); q.trees=p.trees; q.grass=p.grass; q.ice=std::max(p.ice,p.snow); q.sand=p.sand; const double lat=planet::latitude(d), lon=planet::longitude(d);
                for (std::size_t k=0;k<kinds_.size();++k) if (land_[k]<2 && !met_[k] && Fauna::fits(kinds_[k],kinds_[k].slot(),lat,lon,q)) { met_[k]=1; ++land_[k]; } } }      // two patches, not two corners of one
    }
    Living living() const {
        const auto number=[](const LifeModel& m) { return std::atoi(m.file.c_str()+m.file.rfind(':')+1); };
        Living o; for (std::size_t k=0;k<kinds_.size();++k) if (land_[k]>1 || kinds_[k].roosts) o.land.push_back(int(k));
        for (std::size_t k=0;k<swim_.size();++k) if (swim_[k]>1) o.sea.push_back(number(sea_.swim[k].m)); for (std::size_t k=0;k<sit_.size();++k) if (sit_[k]>1) o.sea.push_back(number(sea_.sit[k].m));
        std::sort(o.sea.begin(),o.sea.end()); return o;
    }
    /// For the page: {"land":[...],"sea":[...],"plants":N}: N, how many kinds of plants its woods and thickets have.
    std::string text(const planet::Surface& s) const { const auto o=living(); std::string t; std::set<std::string_view> plants; if (const auto* w=s.wood()) for (const auto& k:w->kinds) plants.insert(k.model); for (const auto* l:{&o.land,&o.sea}) { t+=l==&o.land ? "{\"land\":[" : "],\"sea\":["; for (std::size_t i=0;i<l->size();++i) t+=(i ? "," : "")+std::to_string((*l)[i]); } return t+"],\"plants\":"+std::to_string(plants.size())+"}"; }
private:
    std::vector<Fauna::Kind> kinds_; life::Computed sea_; std::vector<int> land_, swim_, sit_; std::vector<std::uint8_t> met_;
};
/// Of a table as Made.h writes it.
inline Count count(const std::string& table, const std::string& water) {
    const auto at=table.find("\"kinds\":"); std::vector<Fauna::Kind> kinds; if (at!=std::string::npos) kinds=faunaKinds(planet::Json(table.substr(0,at)+"\"planets\":{\"it\":{"+table.substr(at)+"}}"),"it"); return {std::move(kinds),water};
}

} // namespace genesis::world::census
