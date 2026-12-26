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
/// Lore: 0 in heads, 1 more than half in marks. Mind: 0 themselves, 1 most of the work goes on without anybody.
using Leads=std::array<int,kSides>;
struct Turn { double year=0; Side side=Side::Food; int was=0, is=0; };
struct Stage { double from=0, to=0, people=0, watts=0; Leads leads{}; std::vector<Turn> turns; ph::Follow after; };      // people, watts for each: in its last year; turns: what began it, the first stage has none; after: what follows from the form that is led
struct Course { std::vector<Stage> stages; const Stage* at(double year) const { const Stage* o=nullptr; for (const auto& s:stages) if (s.from<=year) o=&s; return o; } };
/// Share of what they know that is in marks and can be read, by years, as decline::Tale::rows has it.
using Kept=std::vector<std::pair<double,double>>;

inline std::string told(Side side, int lead, bool ru) {
    const auto say=[&](Said s) { return std::string(ru ? s.ru : s.en); };
    switch (side) {
        case Side::Food: { if (lead<0) return say({"кормятся чем придётся","eat what they come by"}); const int way=(lead>>5)&15; const bool sea=(lead&3)==int(choice::Place::Sea);
            if (way&fare::Beast) return say({"кормят стада","live by their herds"}); if (way&fare::Lamp) return say({"кормят поля под своим светом","live by fields under light of their own"}); if (!way) return sea ? say({"кормит море","live by what the sea gives"}) : say({"кормит то, что растёт само","live by what grows by itself"});
            if (sea) return say({"кормят поля в море","live by fields in the sea"}); return way&fare::Led ? say({"кормят поля, к которым подвели воду","live by fields with water led to them"}) : say({"кормят поля","live by their fields"}); }
        case Side::Work: { if (!lead) return say({"работают сами","do the work themselves"}); if (lead==1) return say({"работают звери","beasts do the work"}); if (lead==2) return say({"больше всего силы даёт звезда","most of their force is of the star"});
            const int s=(lead-16)/ph::kForms, f=(lead-16)%ph::kForms; return (ru ? "работает сила: " : "a force does the work: ")+say(ph::kSourceSaid[std::size_t(s)])+(ru ? ", ведут " : ", led as ")+say(ph::kFormSaid[std::size_t(f)]); }
        case Side::Home: { static constexpr std::array<Said,4> k{{{"живут на своей планете","live on their planet"},{"ушли с планеты","have left the planet"},{"дошли до других звёзд","have come to other stars"},{"большинство живёт не на планете","most live away from the planet"}}}; return say(k[std::size_t(lead)]); }
        case Side::Lore: return lead ? say({"знания держат в знаках","keep what they know in marks"}) : say({"знания держат в головах","keep what they know in their heads"});
        case Side::Mind: return lead ? say({"за работой почти никто не следит","the work goes on with hardly anybody to mind it"}) : say({"за работой следят сами","mind the work themselves"});
    }
    return {};
}
/// What a stage is called: what began it; the first one, how they live.
inline std::string told(const Stage& s, bool ru) {
    std::string o; if (s.turns.empty()) return told(Side::Food,s.leads[0],ru)+", "+told(Side::Work,s.leads[1],ru); for (const auto& t:s.turns) { if (!o.empty()) o+=", "; o+=told(t.side,t.is,ru); } return o;
}

/// machines need the devices they are made of; what is left out is never asked.
inline Course of(const choice::Home& home, const choice::Story& story, const ph::Tale& tale, const devise::Life* devices=nullptr, const automat::Life* machines=nullptr, const Kept* kept=nullptr) {
    Course o; if (story.years.empty()) return o; const auto& folk=home.folk; const double life=folk.lives; double off=1e9, stars=1e9; for (const auto& c:story.choices) if (!c.learnt) { if (c.what.kind==choice::Kind::Rise) off=std::min(off,c.year); if (c.what.kind==choice::Kind::Room) { off=std::min(off,c.year); if (c.what.form==int(choice::Room::OtherStars)) stars=std::min(stars,c.year); } }
    const auto rowAt=[](const auto& rows, auto& i, double year) { while (i+1<rows.size() && rows[i+1].year<=year) ++i; };
    // The answer of every year.
    std::vector<Leads> all; all.reserve(story.years.size()); std::size_t d=0, m=0, k=0;
    for (const auto& y:story.years) {
        Leads q{}; const double here=std::max(y.people-y.away,1.); q[0]=y.eats;
        // Whose strength: their own is what they eat for a day of work. Below that it is asked who drives the devices of the year, by the joules of each work.
        const auto* n=tale.at(y.year); const int led=n ? 16+int(n->net.source)*ph::kForms+int(n->net.carrier) : 0;
        if (y.awayW>y.homeW && y.awayW>folk.foodW*y.people) q[1]=2;
        else if (led && y.homeW/here>folk.foodW) q[1]=led;
        else if (devices && !devices->years.empty()) {
            rowAt(devices->years,d,y.year); const auto& c=devices->years[d]; double own=0, beasts=0, force=0;
            for (int i=0;i<devise::kNeeds;++i) { const auto& w=devise::kWant[std::size_t(i)]; const auto& by=c.by[std::size_t(i)]; (by.row[0]<0 || by.from<=devise::From::Walk ? own : by.from==devise::From::Beast ? beasts : force)+=w.want*w.joule; }
            q[1]=led && force>std::max(own,beasts) ? led : beasts>own; }
        q[2]=y.away>.5*y.people ? 3 : y.year>=stars ? 2 : y.year>=off ? 1 : 0;
        if (kept && !kept->empty()) { while (k+1<kept->size() && (*kept)[k+1].first<=y.year) ++k; q[3]=(*kept)[k].first<=y.year && (*kept)[k].second>.5; }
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
