#pragma once
// GENESIS, the course of a history: its stages, told from what a people did and not from a list of ages.
//
//   const auto c=course::of(home,story,tale);                       // choice::live() and phenomena::unfold() of one people
//   const auto c=course::of(home,story,tale,&devices,&machines,&kept);   // with devise::unfold(), automat::unfold(), and what of their knowledge is in marks
//   for (const auto& s:c.stages) course::told(s,true)
//
// Five questions are asked of every year, of anybody anywhere: what feeds them, whose strength does the work, where they live, what holds what they know, who minds the work.
// Each has one answer that leads: the one that has more than half, or most of all. A stage begins when another answer takes the lead and keeps it for a life at least; what
// changes within one life is one change. So nobody says how many stages there are, in which order they come or what they are called. A people without fire never has a stage
// of fire, one that is led by living sap has a stage of it, and one that never left its fields has one stage. No engine, no files, no chance.
#include "Automat.h"
#include "Choice.h"
#include "Devise.h"
#include "Lore.h"
#include "Phenomena.h"
#include <algorithm>
#include <array>
#include <string>
#include <utility>
#include <vector>

namespace aiverse::genesis::course {
namespace ph=phenomena; using ph::Said;
// GIVEN(questions): the five questions; every people is asked the same, the answers are its own.
enum class Side : std::uint8_t { Food, Work, Home, Lore, Mind }; inline constexpr int kSides=5;
/// Answers. Food: the key of choice::Thing, -1 nothing yet. Work: 0 themselves, 1 beasts, 2 a star, 16+source*8+form a force that is led. Home: 0 the planet, 1 some beyond it, 2 some at other stars, 3 most beyond it.
/// Lore: 0 in heads, 1 in marks: more than half of what they know, or, where nobody has reckoned that, the counts of their towns. Mind: 0 themselves, 1 most of the work goes on without anybody.
using Leads=std::array<int,kSides>;
struct Turn { double year=0; Side side=Side::Food; int was=0, is=0; };
struct Stage { double from=0, to=0, people=0, watts=0; Leads leads{}; std::vector<Turn> turns; ph::Follow after; };      // people, watts for each: in its last year; turns: what began it, the first stage has none; after: what follows from the form that is led
struct Course { std::vector<Stage> stages; const Stage* at(double year) const { const Stage* o=nullptr; for (const auto& s:stages) if (s.from<=year) o=&s; return o; } };
/// Share of what they know that is in marks and can be read, by years, as decline::Tale::rows has it.
using Kept=std::vector<std::pair<double,double>>;
/// People of the greatest town of one land: those whom the others can feed, shared out among towns as Decline.h does.
// GIVEN(lands): the people live in two dozen lands, as in Decline.h, all alike.
inline double townOf(const choice::Year& y) { const double urban=std::max(y.people-y.away,0.)/24*std::max(1-.9/std::max(y.hand,.9),0.); return urban/(std::max(dmath::log(std::max(urban/1000,1.)),0.)+1); }
/// Does it pay such a town to set its counts down in marks (Lore.h)?
inline bool counts(const choice::Home& home, const choice::Year& y) {
    lore::Desk d; for (std::size_t i=0;i<d.kg.size();++i) d.kg[i]=y.kg[i]; const auto& g=home.ground; d.wet=nation::Ground::ramp(150,700,g.rainMm); d.warmC=g.warmC; d.fine=y.skill[std::size_t(weigh::Skill::Fine)]; d.patience=home.folk.patience; const double town=townOf(y); if (g.under) d.wet=1; return lore::pays(g.mostTown>0 ? std::min(town,double(g.mostTown)) : town,lore::marks(d),d.patience);
}

// GIVEN(course-words): a sentence for every answer; the order in which they are said is the people's own.
inline constexpr int kCurrents=ph::kSources;      // where all about them is water, it is water that blows
inline constexpr std::array<Said,ph::kSources+1> kGives{{{"силу даёт солнце","their force comes from the sun"},{"силу даёт ветер","their force comes from the wind"},{"силу дают реки","their force comes from rivers"},{"силу даёт жар недр","their force comes from the heat of the depths"},{"силу даёт топливо","their force comes from fuel"},{"силу даёт пресная вода у солёной","their force comes from fresh water beside salt"},{"силу дают живые поля","their force comes from living fields"},{"силу дают осколки ядер","their force comes from the shards of nuclei"},{"силу дают слитые ядра","their force comes from nuclei that merge"},{"силу дают течения","their force comes from currents"}}};
inline constexpr std::array<Said,ph::kForms> kLed{{{"её передают светом","it is led as light"},{"её передают жаром","it is led as great heat"},{"её передают теплом","it is led as warmth"},{"её передают движением","it is led as motion"},{"её передают давлением","it is led as pressure"},{"её передают током","it is led as current"},{"её передают звуком","it is led as sound"},{"её передают живым соком","it is led as living sap"},{"её передают горючим газом","it is led as burning gas"}}};
/// One answer in words: one sentence, for a force two.
inline std::vector<Said> said(Side side, int lead) {
    switch (side) {
        case Side::Food: { if (lead<0) return {{"едят что придётся","they eat what they come by"}}; const int way=(lead>>5)&15; const bool sea=(lead&3)==int(choice::Place::Sea);
            if (way&fare::Beast) return {{"кормят стада","they live by their herds"}}; if (way&fare::Lamp) return {{"кормят поля под своим светом","they live by fields under light of their own"}};
            if (!way) return {sea ? Said{"кормит море","they live by what the sea gives"} : Said{"кормит то, что растёт само","they live by what grows by itself"}}; if (sea) return {{"кормят поля в море","they live by fields in the sea"}};
            return {way&fare::Led ? Said{"кормят поля, к которым подвели воду","they live by fields with water led to them"} : Said{"кормят поля","they live by their fields"}}; }
        case Side::Work: { if (!lead) return {{"работают сами","they do the work themselves"}}; if (lead==1) return {{"работают звери","beasts do the work"}}; if (lead==2) return {{"больше всего силы дают полотна у звезды","most of their force comes from sheets round the star"}}; return {kGives[std::size_t((lead-16)/ph::kForms)],kLed[std::size_t((lead-16)%ph::kForms)]}; }
        case Side::Home: { static constexpr std::array<Said,4> k{{{"живут на своей планете","they live on their planet"},{"впервые ушли с планеты","they have left the planet for the first time"},{"дошли до других звёзд","they have come to other stars"},{"большинство живёт не на планете","most live away from the planet"}}}; return {k[std::size_t(lead)]}; }
        case Side::Lore: return {lead ? Said{"города ведут счёт знаками","their towns count in marks"} : Said{"счёт держат в голове","they keep count in their heads"}};
        case Side::Mind: return {lead ? Said{"за работой почти никто не следит","the work goes on with hardly anybody to mind it"} : Said{"за работой следят сами","they mind the work themselves"}};
    }
    return {};
}
/// What a stage is called: what began it; the first one, how they live.
inline std::vector<Said> said(const Stage& s) {
    std::vector<Said> o; const auto put=[&](Side side, int lead) { for (const auto& q:said(side,lead)) o.push_back(q); }; if (s.turns.empty()) { put(Side::Food,s.leads[0]); put(Side::Work,s.leads[1]); } for (const auto& t:s.turns) put(t.side,t.is); return o;
}
inline std::string told(const Stage& s, bool ru) { std::string o; for (const auto& q:said(s)) { if (!o.empty()) o+=", "; o+=ru ? q.ru : q.en; } return o; }

/// machines need the devices they are made of; what is left out is never asked.
inline Course of(const choice::Home& home, const choice::Story& story, const ph::Tale& tale, const devise::Life* devices=nullptr, const automat::Life* machines=nullptr, const Kept* kept=nullptr) {
    Course o; if (story.years.empty()) return o; const auto& folk=home.folk; const double life=folk.lives; double off=1e9, stars=1e9; for (const auto& c:story.choices) if (!c.learnt) { if (c.what.kind==choice::Kind::Rise) off=std::min(off,c.year); if (c.what.kind==choice::Kind::Room) { off=std::min(off,c.year); if (c.what.form==int(choice::Room::OtherStars)) stars=std::min(stars,c.year); } }
    const auto rowAt=[](const auto& rows, auto& i, double year) { while (i+1<rows.size() && rows[i+1].year<=year) ++i; };
    // The answer of every year.
    std::vector<Leads> all; all.reserve(story.years.size()); std::size_t d=0, m=0, k=0;
    for (const auto& y:story.years) {
        Leads q{}; const double here=std::max(y.people-y.away,1.); q[0]=y.eats;
        // Whose strength: their own is what they eat for a day of work. Below that it is asked who drives the devices of the year, by the joules of each work.
        const auto* n=tale.at(y.year); const int led=n ? 16+(home.ground.under && n->net.source==ph::Source::Wind ? kCurrents : int(n->net.source))*ph::kForms+int(n->net.carrier) : 0;
        if (y.awayW>y.homeW && y.awayW>folk.foodW*y.people) q[1]=2;
        else if (led && y.homeW/here>folk.foodW) q[1]=led;
        else if (devices && !devices->years.empty()) {
            rowAt(devices->years,d,y.year); const auto& c=devices->years[d]; double own=0, beasts=0, force=0;
            for (int i=0;i<devise::kNeeds;++i) { const auto& w=devise::kWant[std::size_t(i)]; const auto& by=c.by[std::size_t(i)]; (by.row[0]<0 || by.from<=devise::From::Walk ? own : by.from==devise::From::Beast ? beasts : force)+=w.want*w.joule; }
            q[1]=led && force>std::max(own,beasts) ? led : beasts>own; }
        q[2]=y.away>.5*y.people ? 3 : y.year>=stars ? 2 : y.year>=off ? 1 : 0;
        // Until somebody tells how much of what they know is written: the marks of a town that has to count its stores.
        if (!kept) q[3]=(!all.empty() && all.back()[3]) || counts(home,y);
        else if (!kept->empty()) { while (k+1<kept->size() && (*kept)[k+1].first<=y.year) ++k; q[3]=(*kept)[k].first<=y.year && (*kept)[k].second>.5; }
        if (machines && !machines->years.empty()) { rowAt(machines->years,m,y.year); q[4]=machines->years[m].all<.5; }
        all.push_back(q);
    }
    // A lead counts once it has been kept for a life, or to the end; until then the old one stands.
    std::vector<Turn> turns; Leads now=all.front(); for (int s=0;s<kSides;++s) { const auto a=std::size_t(s); for (std::size_t i=1;i<all.size();) { if (all[i][a]==now[a]) { ++i; continue; } std::size_t j=i; while (j<all.size() && all[j][a]==all[i][a]) ++j; if (j==all.size() || story.years[j].year-story.years[i].year>=life) { turns.push_back({story.years[i].year,Side(s),now[a],all[i][a]}); now[a]=all[i][a]; } i=j; } }
    std::stable_sort(turns.begin(),turns.end(),[](const Turn& a, const Turn& b) { return a.year<b.year; });
    Stage one; one.from=story.years.front().year; one.leads=all.front(); o.stages.push_back(one);
    for (const auto& t:turns) {
        auto& last=o.stages.back(); if (t.year-last.from<life) { const auto a=std::size_t(t.side); last.leads[a]=t.is; if (o.stages.size()==1) continue; const auto same=std::find_if(last.turns.begin(),last.turns.end(),[&](const Turn& q) { return q.side==t.side; }); if (same==last.turns.end()) last.turns.push_back(t); else same->is=t.is; continue; }
        Stage s; s.from=t.year; s.leads=last.leads; s.leads[std::size_t(t.side)]=t.is; s.turns={t}; o.stages.push_back(std::move(s));
    }
    for (std::size_t i=0;i<o.stages.size();++i) { auto& s=o.stages[i]; s.to=i+1<o.stages.size() ? o.stages[i+1].from : story.years.back().year; const choice::Year* y=&story.years.front(); for (const auto& q:story.years) if (q.year<=s.to) y=&q; s.people=y->people; s.watts=(y->homeW+y->awayW)/std::max(y->people,1.); const ph::Turned* n=tale.at(s.to-1e-6); if (n && s.leads[1]>=16) s.after=n->after; }
    return o;
}
} // namespace aiverse::genesis::course
