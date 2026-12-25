#pragma once
// The coat of a beast of the cold, long enough to hang (Genome::coat), and the teeth it clears the snow with (tusk). Creature.h calls woolly() once.
// The locks are of the kind that coarser copies draw fewer and broader, so far away the coat costs little and keeps its outline.
#include <vector>

namespace aiverse::genesis::creature::detail {
template<class M> void woolly(M& m) {
    const Genome& g=m.g; if (g.plan!=Plan::walker || g.guise) return; const double s=g.skull, T=g.trunk; const V H=m.body.headAt;
    const auto onto=[&](V p) { for (int i=0;i<12;++i) p=p-m.flesh.slope(p,s*.01)*(m.flesh.at(p)*.9); return p; };
    // Out of the corners of the mouth, down and apart, then up and in again: one curve that shovels.
    if (g.tusk>0) for (int i=0;i<g.tusks;++i) for (int side:{1,-1}) { const double L=g.tusk*(i ? .48 : 1), r=s*(i ? .060 : .088); const V p=onto(H+V{side*s*(i ? .30 : .20),-s*(i ? .10 : .20),s*(i ? .34 : .52)}); m.horn(p,{side*(i ? .75 : .42),-.62,.85},{side*(i ? -.2 : -.75),i ? 1.5 : 1.75,.15},L,r,m.head,9); }
    if (g.coat<=0) return;
    // Hair starts on the flank and hangs: along the skin while there is skin under it, straight down from there; never to the ground.
    const auto lock=[&](V p, V fall, double L, double w, std::vector<std::pair<int,double>> ws, int kind) {
        p=onto(p); L=std::min(L*m.dice.in(.72,1.18),std::max(.05*T,p.y-g.hip*.20)); fall=unit(fall+V{m.dice.in(-.10,.10),0,m.dice.in(-.16,.16)}); p=p-m.flesh.slope(p,s*.02)*(L*.03); Thin t; t.what=6; t.kind=kind; const int n=5;
        for (int i=0;i<=n;++i) { const double q=double(i)/n; const V nn=m.flesh.slope(p,s*.02), across=unit(cross(fall,nn)); const double wide=w*(i==n ? .05 : std::pow(1-q,.45)*(.75+.5*q)); t.rows.push_back(M::lens(p+across*wide,p-across*wide,nn,w*.30*(1-q)+.0015,wide*.25,2)); t.weights.push_back(ws);
            V go=unit(fall-nn*std::min(0.,dot(fall,nn))+nn*(.16*(1-q))); p=p+go*(L/n); const double f=m.flesh.at(p), least=w*(.30+.25*q); if (f<least) p=p+m.flesh.slope(p,s*.02)*(least-f); }
        m.thin.push_back(std::move(t)); };
    const V up{0,1,0}; int put=0;
    for (int row=0;row<6;++row) { const int many=row<2 ? 20 : 24; for (int i=0;i<many;++i) for (int side:{1,-1}) { const double f=mix(.02,.99,(i+.5*(row%2))/many), a=.30+row*.31; const V c{0,g.hip+g.deep*.12+g.slope*g.hip*f,-T/2+T*f}, out{side*std::sin(a),std::cos(a),0};
            const V p=row<3 ? m.top(f,side*g.wide*(.03+.16*row)) : c+out*(g.wide*.75); lock(p,{side*.10,-1,-.18},g.coat*(row<2 ? .42 : .55+.11*row),T*.040,{{m.boneOf(f),1.}},(put++)%2); } }
    // A cap between the ears, a beard, and long hair under the neck.
    if (!m.necks.empty()) { const int nb=m.necks[m.necks.size()/2]; for (int i=0;i<18;++i) { const double a=mix(-1.9,1.9,(i+.5)/18); lock(mix(H,m.body.bones[std::size_t(m.necks[0])].at,m.dice.in(.25,.9))+V{std::sin(a)*g.wide*.4,std::cos(a)*g.deep*.45,0},{std::sin(a)*.2,-1,-.1},g.coat*.62,T*.036,{{nb,1.}},(put++)%2); } }
    for (int i=0;i<16;++i) { const double a=i*2.399963, r=.30*std::sqrt((i+.5)/16.); lock(H+V{std::cos(a)*r*s,s*.7,s*(.06+r*std::sin(a))},{std::cos(a)*.7,-.35,.25+std::sin(a)*.8},s*.55,s*.075,{{m.head,1.}},(put++)%2); }
}
} // namespace aiverse::genesis::creature::detail
