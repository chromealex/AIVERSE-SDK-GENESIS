#pragma once
// The ornament of a town, from its taste (src/Taste.h) to what the shader of Abodes.h lays on walls. No renderer.
//   town.dress=Tastes(numbers, history, land).of(life, year, land, folk);        for the worker; the first call grows the styles of all towns
//   ornamentTiles(town.dress, field, border)                                     two pictures that repeat: the pattern, and the strip that runs round the house over its doors
// A pattern is put on what takes paint or a chisel: walls of earth, lime, stone, shell, metal. Not on thatch, twigs, felt and ice.
#include <memory>
#include "AbodePlan.h"
#include "TasteNation.h"

namespace genesis::world::abode {

/// What one hour of work is worth to them comes from what is left over; by age, as in tools/world/taste_sheet.mjs, more in a town larger than others.
class Tastes {
public:
    Ornament of(const planet::Json& j, const nation::History& h, double radius, std::size_t life, double year, const Land& l, const Folk& f) {
        Ornament o; if (!h.any || !l.known || life>=h.lives.size()) return o; namespace T=aiverse::genesis::taste; if (!grown_) { const auto w=tasteWorld(j); who_=T::folk(h.folk,T::kinOf(h.folk,w.rainMm),w,int(h.ways.craft)); seats_=tasteSeats(h); told_=T::grow(who_,seats_,h.from,std::max(h.from+1,300.),radius/1000,[&](double y) { return tasteReach(h.era(y)); }); grown_=true; }
        std::size_t town=seats_.size(); for (std::size_t i=0;i<seats_.size();++i) if (seats_[i].id==h.lives[life].id) town=i; if (town>=seats_.size()) return o;
        const auto people=[&](double y) { fabric::People p; p.way=fabric::Way(int(manner(l,f))); p.age=int(h.era(y)); p.can=l.can[std::size_t(p.age)]; p.fire=f.fire; p.taste=f.seed; p.tallM=f.tall; return p; };
        const auto now=people(year); const auto wall=fabric::weave(l.place,now).wall; const auto paints=tastePaints(l.place,now); const auto ages=T::ages(told_,town,fabric::weave(l.place,people(0)).wall.colour,[&](double y) { return tastePaints(l.place,people(y)); }); const auto& s=told_.at(town,year); const auto before=T::lookAt(ages,year); const auto look=T::look(who_,s,paints,wall.colour,&before);
        static constexpr double kSpare[]{.1,.1,.7,10,15,20,25,25,25,25}; double sum=0, own=1; int some=0; for (std::size_t i=0;i<h.lives.size();++i) if (const double v=nation::detail::alive(h.lives[i],year); v>0) { sum+=v; ++some; if (i==life) own=v; }
        const double spare=kSpare[std::size_t(h.era(year))]*std::pow(std::max(own,1.)*some/std::max(sum,1.),.15); const auto d=T::adorn(who_,s,look,tasteWall(wall,60),paints,T::Purse{5,spare,23,.9+spare}); if (d.cover<=0) return o;
        o.motif=look.motif; o.border=look.border; o.unit=float(d.unit); o.cover=float(d.cover); o.relief=float(d.relief); o.gloss=float(d.gloss); o.layers=d.layers; o.colours=d.colours; o.whole=d.whole ? 1 : 0; for (std::size_t i=0;i<3;++i) if (const int k=look.paint[i]; k>=0) for (std::size_t c=0;c<3;++c) o.dye[i][c]=float(paints[std::size_t(k)].colour[c]); return o;
    }
private:
    aiverse::genesis::taste::Folk who_; std::vector<aiverse::genesis::taste::Seat> seats_; aiverse::genesis::taste::Tradition told_; bool grown_=false;
};
} // namespace genesis::world::abode
