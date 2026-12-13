// Standalone probes on the packaged headers. Never feed diagnostic data to the M19 ledger.
#include "Core20Integration.h"
#include "Core20Report.h"
#include "Core20Selection.h"
#include "Core20Evidence.h"
#include "Core20Coupling.h"
#include "Core20Compute.h"
#include "Core20Transport.h"
#include "Core20Atmosphere.h"
#include "Core20Ocean.h"
#include <iostream>
#include <cmath>
namespace g=aiverse::genesis::core20;
using namespace g;
static void check(bool valid) {
    if (!valid) throw std::invalid_argument("Core20 diagnostic mismatch");
}

static void digital() {
    aiverse::World w;
    const auto id=w.create();
    Config c;
    w.add<State>(id,opening(c));
    metrics::Stream metrics(c);
    evidence::Tracker tracker(2);
    selection::Summary selective;
    std::vector<ancestry::Window> accepted;
    I intervals=0;
    for (I i=0;i<c.windows;++i) {
        const auto before=w.get<State>(id);
        Step receipt;
        commit(w,id,i,[&](const State&,const Step& t){ receipt=t; return std::string{}; });
        const auto& after=w.get<State>(id);
        coupling::validate(before,receipt,after);
        accepted.push_back(ancestry::project(before,receipt,after.nodes));
        selective=selection::add(selective,selection::observe(before,receipt,after));
        tracker.append(evidence::project(after,receipt));
        const auto m=metrics.observe(after,receipt);
        check(m.maxDepth==after.maxDepth && m.coexist==after.coexist && m.births==after.births);
        if (after.index==8) {
            const auto payload=metrics.save();
            metrics=metrics::Stream::resume(c,16,8,payload,hash(payload));
            check(metrics.summary()==m);
        }
        if (auto row=report::closed(metrics)) {
            ++intervals;
            check(row->alive==I(after.nodes.size()) && row->historyDepth==after.maxDepth);
        }
    }
    const auto proof=ancestry::prove(c,accepted);
    const auto observed=tracker.finish(c.windows);
    check(selective.complete() && proof.chain.size()==3 && proof.peak==selective.maxDepth &&
          observed.historicalDepth==std::uint64_t(proof.peak) && intervals==6);
    std::cout<<"digital "<<proof.peak<<" "<<proof.alive<<" "<<intervals<<"\n";
}
static void column() {
    auto sunlight=forcing::dated(forcing::Site::EQ,forcing::epoch,43200,44100);
    g::atmosphere::Boundary surface{280.,.7,.98,{400,0,0,0,0},{}};
    std::vector<aiverse::genesis::atm::Layer> layers{{80000,270,4000},{30000,230,4000}};
    auto flux=g::atmosphere::evaluate(sunlight,surface,layers);
    g::ocean::Input x{g::ocean::Medium::marine,0.,64000.,2250.56256,1753600000.};
    const auto sea=g::ocean::exchange(x,{43200,44100,0.,flux.surface_J},43200,43200,44100);
    check(std::abs(sea.enthalpy_J-x.enthalpy_J-flux.surface_J)<=.016 && sea.salt_kg==x.salt_kg);
    layers.back().temperatureK=180;
    auto gate=g::atmosphere::screen(surface.surface_K,layers);
    check(gate.reason=="spectral_domain" && gate.layer==1);
    bool rejected=false;
    try { (void)g::atmosphere::evaluate(sunlight,surface,layers); }
    catch (const std::invalid_argument&){ rejected=true; }
    check(rejected);
    std::cout.precision(15);
    std::cout<<"column "<<flux.surface_J<<" "<<sea.enthalpy_J<<" "<<gate.reason<<"\n";
}
static void dilute() {
    std::array<ChemistryInput,2> cells{{
        {{200000,1},{200000000,1},100000,298150,101325,0,true},
        {{100000,1},{100000000,1},100000,298150,101325,0,true}}};
    for (I i=0;i<=16;++i) {
        std::array<ChemistryReply,2> replies;
        compute::diagnose(cells,replies);
        for (I j=0;j<2;++j) {
            const auto& a=cells[j];
            auto c=a.carbonMmol,k=a.alkalinityMicroEq;
            coupling::Stamp stamp{coupling::Origin::mol1Transport,std::uint64_t(2*i+j+1)};
            coupling::Sample sample{coupling::Medium::dilute,stamp,
                {c.numerator,c.denominator,stamp},{k.numerator,k.denominator,stamp},
                a.volumeL,a.temperatureMilliK,a.pressurePa,0};
            const auto v=coupling::checkedChemistry(sample).state;
            check(replies[j].value && v.phMilli==replies[j].value->state.phMilli);
            auto wrong=sample;
            wrong.carbon.unit=coupling::Unit::lotMg;
            check(!coupling::diagnose(wrong).value);
            wrong=sample;
            wrong.alkalinity.stamp.snapshot=0;
            check(!coupling::diagnose(wrong).value);
            std::cout<<"cell "<<i<<" "<<j<<" "<<c.numerator<<" "<<c.denominator
                     <<" "<<k.numerator<<" "<<k.denominator<<" "<<v.phMilli<<" "<<v.co2Mmol
                     <<" "<<v.bicarbonateMmol<<" "<<v.carbonateMmol<<"\n";
        }
        if (i<16) {
            auto t=transport::propose(cells[0],cells[1],10000);
            cells={t.a,t.b};
        }
    }
}

int main() try {
    digital();
    column();
    dilute();
} catch (const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
