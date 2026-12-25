// The odds of life (src/ExoplanetOdds.h): conditions and the chance of life kept
// apart, always a range, the young star's water loss, the reply keys and the
// words that never claim life. Writes the table for numeric-mode parity.
#include "ExoplanetCatalog.h"
#include "ExoplanetOdds.h"
#include "ExoplanetReply.h"
#include "engine/platform/PluginJson.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>

namespace ex=aiverse::genesis::exoplanet;
namespace od=aiverse::genesis::exoplanet::odds;
namespace bio=aiverse::genesis::exoplanet::biosphere;
using aiverse::plugins::json::Value;

int main(int argc,char** argv) {
    std::ostringstream out;
    int failed=0;
    auto check=[&](bool ok,const std::string& what) { if (!ok) { ++failed; std::cerr<<"FAIL "<<what<<"\n"; } };
    auto num=[](double x) { return ex::number(x); };
    std::map<std::string,od::Report> all;
    for (const char* id : {"earth","mars","venus","proxima-b","trappist-1e","lhs-1140b"}) {
        const auto r=all[id]=od::assess(ex::find(id)->make(),16);
        out<<id<<" samples "<<r.samples<<" hidden "<<num(r.hidden)<<"\n";
        double above=1;
        for (int k=0;k<od::kindCount;++k) {
            const auto& l=r.levels[std::size_t(k)];
            const std::string what=std::string(id)+" "+od::names[k];
            out<<"  "<<od::names[k]<<" conditions "<<num(l.conditionsLow)<<"-"<<num(l.conditions);
            for (const auto& g : l.given) out<<" ["<<num(g.mean)<<" "<<num(g.low)<<" "<<num(g.high)<<"]";
            out<<"\n    "<<od::text(r,od::Kind(k),false)<<"\n";
            check(l.conditions>=0 && l.conditions<=1+1e-9 && l.conditionsLow<=l.conditions,what+": shares");
            check(l.conditions<=above+1e-9,what+": a higher level needs more");
            above=l.conditions;
            check(l.estimated()==(l.conditions>0),what+": a chance only where the conditions hold");
            if (l.estimated()) check(l.low()>=0 && l.high()<=1+1e-9 && l.low()<l.high(),what+": the chance is a range");
        }
    }
    // Earth: every condition holds, nothing to vary; a coarse history agrees with the full one.
    {
        const auto& e=all["earth"];
        check(e.samples==1,"earth has no catalogue errors");
        for (const auto& l : e.levels) check(l.conditionsLow==1 && l.conditions==1,"earth meets every condition");
        for (std::size_t h=0;h<2;++h) {
            const auto full=bio::predict(bio::earthTrack(),bio::defaultPosterior(od::readings[h]),bio::Settings{},e.atGyr,false);
            for (std::size_t k=0;k<od::kindCount;++k)
                check(std::fabs(e.levels[k].given[h].mean-full.steps[std::size_t(od::steps[k])].byNow)<0.02,std::string("coarse clocks match paper B: ")+od::names[k]);
        }
        // Life begun raises the chance of what follows it.
        check(e.levels[od::photosynthesis].low(true)>e.levels[od::photosynthesis].low(),"given life, photosynthesis is likelier");
    }
    check(all["mars"].hidden==1 && !all["mars"].levels[od::life].estimated(),"mars: water below ground only, no chance given");
    check(all["venus"].hidden==0 && all["venus"].levels[od::life].conditions==0,"venus: nothing");
    // Proxima b, once "plants 100 %": light and water in every sample, but none if the young star's
    // water loss is counted, and even then photosynthesis is anything from rare to likely.
    {
        const auto& l=all["proxima-b"].levels[od::photosynthesis];
        check(l.conditions==1 && l.conditionsLow==0,"proxima b: 0 to 100 % of samples");
        check(l.low()<0.05 && l.high()>0.95,"proxima b: photosynthesis unknown");
    }
    // Rock without any iron still fits about a third of LHS 1140 b's samples (Cadieux et al. 2024 find a
    // core of 4 +4-3 % if it has no water, and call that implausible for this star); a deep ocean the rest.
    {
        const auto& l=all["lhs-1140b"].levels[od::life];
        check(l.conditions==1 && l.conditionsLow>0.5 && l.conditionsLow<1,"lhs 1140 b: water in every sample, a deep ocean in most");
    }
    // The low end is the prior's, not the data's: with rarer origins allowed it falls.
    {
        bio::Settings wide;
        wide.slowestGyr=1e6;
        const auto r=bio::predict(bio::earthTrack(),bio::posterior(bio::Hypothesis::hard,wide),wide,4.57,false);
        const double low=r.steps[bio::life].byNowLow;
        out<<"earth life, steps up to 1e6 Gyr: low "<<num(low)<<"\n";
        check(low<all["earth"].levels[od::life].low()/10,"a wider prior lowers the chance of life");
    }
    // The range does not hang on the random draw.
    {
        bio::Settings other;
        other.seed+=1000003;
        const auto post=bio::posterior(bio::Hypothesis::hard,other);
        const auto draws=bio::draws(other,other.paths,other.seed);
        std::vector<std::pair<double,double>> v;
        for (const auto& rates : post.draws) {
            double sum=0;
            for (const auto& d : draws) sum+=bio::chance(bio::earthTrack(),rates,d,4.57)[bio::life];
            v.push_back({sum/double(draws.size()),1});
        }
        const auto again=od::detail::range(v);
        out<<"earth life, another draw: "<<num(again.low)<<" "<<num(again.high)<<"\n";
        check(std::fabs(again.low-all["earth"].levels[od::life].low())<0.03 && again.high>0.99,"another draw gives the same range");
    }
    // Animals need air they can breathe, not oxygen alone (ExoplanetOrganisms.h).
    {
        auto in=ex::catalog::earth();
        const auto noted=[](const ex::Planet& p,const char* words) { for (const auto& n : p.notes) if (n.find(words)!=std::string::npos) return true; return false; };
        check(od::allows(ex::derive(in),od::animals),"earth's air carries animals");
        in.carbonDioxidePpm=100000;
        const auto p=ex::derive(in);
        check(!od::allows(p,od::animals) && od::allows(p,od::photosynthesis),"10 % CO2: plants, no animals");
        check(p.stage==ex::Stage::plants && noted(p,"kPa of CO2 in the air would kill"),"10 % CO2: the verdict says the same, and why");
        in.carbonDioxidePpm=420; in.temperatureC=55;
        const auto hot=ex::derive(in);
        check(hot.stage==ex::Stage::plants && noted(hot,"hotter than any animal stands"),"55 C: plants, no animals");
        in.temperatureC=130; in.pressurePa=1e6;
        const auto boiling=ex::derive(in);
        check(boiling.liquidWater && boiling.stage==ex::Stage::none && !od::allows(boiling,od::life),"water at 130 C: no known life");
        // No animal evolves in the ages when the air would kill it.
        const auto t=bio::track(ex::find("lhs-1140b")->make(),{1,2,3,4,5});
        check(t.liquidGyr>4 && t.lightGyr>4 && t.animalGyr==0,"lhs 1140 b, 1.2 bar of CO2: no time for animals");
        check(bio::earthTrack().animalGyr>3,"earth: gigayears fit for animals");
    }
    // One planet, one answer: on the same samples the stage, the odds and the limits of Earth's
    // organisms count the same worlds.
    for (const char* id : {"kepler-442b","kepler-452b","trappist-1e","teegarden-b"}) {
        const auto in=ex::find(id)->make();
        const auto drawn=ex::uncertainty::draw(in,48);
        const auto spread=ex::uncertainty::run(in,drawn);
        const auto odds=od::assess(in,drawn);
        int stage=0;
        for (const auto& [k,n] : spread.stage) if (k=="animals") stage=n;
        out<<id<<" animals in "<<stage<<" of 48 samples\n";
        check(std::fabs(odds.levels[od::animals].conditions*48-stage)<1e-6,std::string(id)+": stage and odds agree on animals");
        for (const auto& p : drawn.planets) {
            const auto fits=ex::organisms::assess(p);
            for (std::size_t i=0;i<fits.size();++i) if (std::string(ex::organisms::groups()[i].id)=="animals")
                check(!p.allows.animals || fits[i].surface.anywhere,std::string(id)+": animals only where Earth's could live");
            check(p.stage!=ex::Stage::animals || p.allows.animals,"stage animals needs the conditions");
            check(p.stage<ex::Stage::plants || p.allows.photosynthesis,"stage plants needs the conditions");
            check(p.stage<ex::Stage::microbial || p.allows.life,"stage microbial needs the conditions");
        }
    }
    check(od::percent(0)=="<1" && od::percent(1)==">99" && od::share(0,1)=="0 to 100 %","words: no certain chance");
    // Reply: the block, the claim and the words.
    auto reply=[&](const std::string& args) { return aiverse::plugins::json::parseOr(ex::reply::reply(args)); };
    const auto p=reply(R"({"planet":"proxima-b","biomes":false,"evolve":false,"future":false,"levers":true,"odds":16})");
    check(p["odds"]["levels"].arr.size()==3 && p["odds"]["samples"].i64()==16 && !p["odds"]["assumption"].str().empty(),"reply carries the odds");
    check(p["odds"]["levels"].arr[0]["given"]["low"].num()<p["odds"]["levels"].arr[0]["given"]["high"].num(),"reply: a range");
    check(p["odds"]["levels"].arr[2]["given"].type==Value::Type::Null && p["odds"]["hidden"]["given"].type==Value::Type::Null,"reply: null where no chance is given");
    check(p["verdict"]["claim"].str()=="conditions" && p["verdict"]["stage"].str()=="plants","the stage is a condition");
    check(p["verdict"]["means"].str().find("not known")!=std::string::npos,"the verdict says what it means");
    for (const auto& w : p["why"].arr) if (w["topic"].str()=="life") check(w["because"].str().rfind("Conditions allow",0)==0,"why: conditions, not life");
    check(p["levers"]["baseline"].str().find("conditions allow")!=std::string::npos,"levers: conditions, not life");
    auto claim=[&](const std::string& args) { return reply(args)["verdict"]["claim"].str(); };
    const std::string plain=R"(,"biomes":false,"evolve":false,"future":false})";
    check(claim(R"({"planet":"earth")"+plain)=="observed","life is observed on Earth");
    check(claim(R"({"planet":"earth","semiMajorAU":1.1)"+plain)=="conditions" && claim(R"({"planet":"earth","atAgeGyr":2)"+plain)=="conditions","but not on a changed Earth");
    bool refused=false;
    try { reply(R"({"planet":"earth","odds":8})"); } catch (const std::invalid_argument&) { refused=true; }
    check(refused,"odds needs 16..256 samples");
    out<<"failed "<<failed<<"\n";
    std::cout<<out.str();
    if (argc>1) std::ofstream(argv[1])<<out.str();
    return failed ? 1 : 0;
}
