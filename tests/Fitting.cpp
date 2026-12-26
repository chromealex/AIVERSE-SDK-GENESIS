// Clothes for bodies nobody planned (src/Fitting.h), on those of IntegumentTrial.h: who has fur enough gets no cloth, who is bare and cold does, nothing hangs over an eye, cloth goes with the trunk and not with a leg, and all of it is the same twice.
#include "Fitting.h"
#include "IntegumentTrial.h"
#include <cstdio>

using namespace aiverse::genesis; namespace G=integument; using creature::V;
static int failed=0;
static void check(bool ok, const std::string& what, double a=0, double b=0) { if (ok) return; ++failed; std::printf("FAILED %s: %.3f %.3f\n",what.c_str(),a,b); }

/// The same body to the tailor's scales: how heavy, how thick its hair.
static soma::Body weighed(const G::Form& f, double hair) {
    soma::Body b; double low=1e9, high=-1e9; for (const auto& q:f.bones) { soma::Rod r; r.a={q.a.x,q.a.y,q.a.z}; r.b={q.b.x,q.b.y,q.b.z}; r.wideA=r.highA=2*q.ra; r.wideB=r.highB=2*q.rb; r.parent=q.parent; b.rods.push_back(r); soma::Coat c; c.cover=hair>0 ? soma::Cover::fur : soma::Cover::bare; c.length=hair; c.share=1; b.coats.push_back(c); b.mass+=1000*3.14*q.ra*q.rb*creature::len(q.b-q.a); for (V p:{q.a,q.b}) { low=std::min(low,p.y); high=std::max(high,p.y); } }
    b.height=high-low; b.life.walk=1; b.life.run=3; b.life.warm=1; b.colour={.4,.3,.2}; return b; }

int main() {
    attire::Land cold; cold.meanC=2; attire::Land hot=cold; hot.meanC=31; int dressed=0, strapped=0;
    for (const auto& t:G::trial::kAll) { const std::string name=t.name; const auto f=t.make(); const auto fit=fitting::take(f); check(!fit.core.empty() && fit.R>0,name+": no trunk"); check(!fit.any || fit.to>fit.from,name+": a cloth of no length",fit.from,fit.to);
        const auto bare=weighed(f,0), furry=weighed(f,.09); check(fitting::coat(furry)>2 && fitting::coat(bare)==0,name+": the warmth of its coat",fitting::coat(furry),fitting::coat(bare));
        const auto me=fitting::wearer(fit,bare,{0},7,1), warm=fitting::wearer(fit,furry,{0},7,1); const auto worn=fitting::outfit(me,cold); check(!worn.clothes.pieces.empty(),name+": bare in the cold"); check(fitting::outfit(warm,hot).clothes.pieces.empty(),name+": a fur coat over fur, in the heat");
        if (!fit.any) continue;
        const auto naked=G::make(f,1); auto a=naked, b=naked; fitting::dress(a,f,fit,worn.clothes); fitting::dress(b,f,fit,worn.clothes); const auto &x=a.body, &y=b.body; dressed+=x.copies[0].size()>naked.body.copies[0].size(); strapped+=!worn.clothes.straps.empty(); std::vector<char> leg(x.bones.size(),0); for (std::size_t i=0;i<f.bones.size();++i) if (f.bones[i].stands) leg[std::size_t(a.joint[i])]=1; for (int i:fit.core) leg[std::size_t(a.joint[std::size_t(i)])]=0;
        check(x.copies.size()==naked.body.copies.size(),name+": copies"); std::size_t before=~std::size_t(0);
        for (std::size_t l=0;l<x.copies.size();++l) { std::size_t faces=0; bool same=x.copies[l].size()==y.copies[l].size(); for (std::size_t s=naked.body.copies[l].size();s<x.copies[l].size();++s) { const auto& w=x.copies[l][s]; faces+=w.points.size(); if (!same || y.copies[l][s].points.size()!=w.points.size()) { same=false; continue; }
                for (std::size_t i=0;i<w.points.size();++i) { const auto &p=w.points[i], &q=y.copies[l][s].points[i]; double sum=0, foot=0; for (int k=0;k<4;++k) { check(p.weight[k]>=0 && (p.weight[k]==0 || p.joint[k]<x.bones.size()),name+": a joint that is not there"); sum+=p.weight[k]; if (p.weight[k]>0 && p.joint[k]<leg.size() && leg[p.joint[k]]) foot+=p.weight[k]; same&=p.joint[k]==q.joint[k] && p.weight[k]==q.weight[k]; }
                    if (!std::isfinite(p.p.x+p.p.y+p.p.z+p.n.x+p.n.y+p.n.z) || std::fabs(sum-1)>1e-3) { check(false,name+": a point that is not a point",sum); break; } check(foot<.5,name+": cloth that walks with a foot",foot); same&=p.p.x==q.p.x && p.p.y==q.p.y && p.p.z==q.p.z; } }
            check(same,name+": not the same twice"); check(faces<=before,name+": a coarser copy has more"); before=faces; }
        // An eye looks out: nothing that is worn stands within 45 degrees of where it looks, nor before the mouth.
        { const auto h=fitting::hides(a,f,fit,naked.body.copies[0].size()); check(h.cloth+h.gear==0,name+": something hangs before its face",h.cloth,h.gear); } }
    { const auto f=G::trial::kAll[0].make(); const auto fit=fitting::take(f); auto b=weighed(f,0); b.life.water=1; b.life.swim=2; b.life.walk=b.life.run=0; for (double C:{4.,28.}) for (double dim:{0.,1.}) { attire::Land sea; sea.meanC=C; sea.dim=dim; const auto o=fitting::outfit(fitting::wearer(fit,b,{0},7,1),sea); check(o.clothes.pieces.empty(),"cloth in the water",C,dim); check(!o.clothes.bags.empty(),"empty hands in the water",C,dim); check(dim<1 || o.clothes.jewels.empty(),"jewels where nobody sees them",C,dim); } }
    check(dressed>=6,"hardly any of them can be dressed",dressed); check(strapped>0,"nobody carries a thing"); if (!failed) std::printf("fitting ok, %d dressed\n",dressed); return failed ? 1 : 0;
}
