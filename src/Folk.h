#pragma once
// What the leaf-eared folk of a mossy moon wear and carry: a mantle plaited of bast with a ragged edge, a wide hat of straw, a pole with a lamp
// on a hook, a basket on the back, a string of seeds. The body is made in Creature.h (Maker::leafEared), its fur grows in the scene (Pelt.h).
// Included by Creature.h.

namespace aiverse::genesis::creature::folk {

/// Puts clothes and tools on every copy of a finished body. m: the maker with its flesh, bones and hands.
inline void dress(const detail::Maker& m, Body& b) {
    const Genome& g=m.g; const double s=g.skull; const V head=b.headAt; const int first=kCopies-int(b.copies.size()), chest=m.spine[2]; const V heart=b.bones[std::size_t(chest)].at;
    // Out of the body along a ray until the skin is `off` behind.
    const auto over=[&](V from, V way, double off) { double t=0; for (int i=0;i<60;++i) { const double f=m.flesh.at(from+way*t)-off; if (f>-1e-4) break; t+=std::max(-f*.9,4e-4); } return from+way*t; };
    // The same about the trunk and the shoulders, but never out along an arm that is held forward.
    const auto round=[&](V from, V way, double off) { const V p=over(from,way,off); const double d=len(p-from), most=g.wide*.56+off; return d>most ? from+way*most : p; };
    for (int l=0;l<int(b.copies.size());++l) {
        const int copy=l+first; if (copy==3) continue;
        arbor::Maker a(g); a.copy=copy; a.dice=Dice(g.seed^0xf01c); const auto fine=[&](int n) { return copy==0 ? n : copy==1 ? std::max(3,n/2) : std::max(2,n/4); };
        // Everything made since `from` hangs on one bone, or on the bones of the flesh under it.
        std::size_t from=0; const auto hold=[&](int bone) { for (;from<a.all.size();++from) for (auto& p:a.all[from].points) { for (int k=0;k<4;++k) { p.joint[k]=0; p.weight[k]=0; } p.joint[0]=std::uint8_t(bone); p.weight[0]=1; } };
        // Cloth has two faces.
        const auto lined=[&](double thick, double shade=.55) { Sheet back=a.all.back(); for (int i=0;i<back.rows;++i) std::reverse(back.points.begin()+i*back.cols,back.points.begin()+(i+1)*back.cols); for (auto& p:back.points) { p.p=p.p-p.n*thick; p.n=p.n*-1; p.tint=p.tint*shade; } a.all.push_back(std::move(back)); };
        if (g.guise!=4) {      // the mantle: longer behind and over one shoulder than over the other
            const double top=heart.y+g.trunk*.25, fall=g.trunk*(g.guise==3 ? .78 : .56); const V dye=g.guise==1 ? V{.95,.62,.34} : g.guise==2 ? V{.80,.92,.55} : V{.62,.66,.95};
            const auto mantle=[&](double u, double v) { const double f=2*kPi*v, long_=fall*(1+.28*std::cos(f+kPi*.75)), rag=.012*std::sin(f*17)+.008*std::sin(f*41); const double y=top-(long_+rag*u)*u; return round({0,y,heart.z*.6},{std::sin(f),0,std::cos(f)},s*(.05+.10*u)+(.003+.010*u)*(1+std::sin(f*8+std::sin(f*3)))); };
            for (int part=0;part<3;++part) { a.sheet(arbor::Weave,0,fine(14),fine(16),[&](double u, double v) { return mantle(1-u,(part+v)/3); },{0,.8,0,1},dye); lined(.004); }
            a.tube(arbor::Rope,1,[&](double t) { return mantle(0,t); },[&](double) { return .010; },.6,fine(30),copy ? 4 : 6,V{.75,.60,.42});
            for (int i=0;i<(copy ? 0 : 44);++i) { const double v=(i+.5)/44; const V p=mantle(1,v); const double q=a.dice.in(.035,.065); a.tube(arbor::Rope,0,[=](double t) { return p+V{.004*std::sin(t*5+i),.006-q*t,.004*std::cos(t*4+i)}; },[](double t) { return .0028*(1-.6*t); },.1,3,3,V{.9,.72,.48}); }
            for (;from<a.all.size();++from) for (auto& p:a.all[from].points) { m.flesh.hang(p); for (int k=0;k<4;++k) if (p.weight[k]>0 && std::find_if(m.arms.begin(),m.arms.end(),[&](const auto& q) { return q[1]==p.joint[k] || q[2]==p.joint[k]; })!=m.arms.end()) p.joint[k]=std::uint8_t(chest); }
        }
        const auto& right=m.hands[1]; const V grip=right.at+right.way*(right.size*.18)+right.palm*(right.size*.22);
        if (g.guise==1) {      // a pole with a crook, a paper lamp swings from it
            const V up=unit(V{-.05,1,.07}), end=grip+up*.62; a.pole(grip-up*(grip.y*.94),end,.0115,.0085,copy ? 5 : 8,.010); const auto crook=[=](double t) { const double f=kPi*1.15*t; return end+V{0,std::sin(f)*.075,(1-std::cos(f))*.075}; }; a.tube(arbor::Bark,1,crook,[](double t) { return .0085*(1-.45*t); },.25,fine(12),copy ? 4 : 7); a.lash(end-up*.02,up,.0125,.05);
            const V hook=crook(1), c=hook-V{0,.125,0}; a.tube(arbor::Rope,0,[=](double t) { return mix(hook,c+V{0,.055,0},t); },[](double) { return .0025; },.08,2,3);
            a.sheet(arbor::Lamp,0,fine(12),copy ? 8 : 16,[=](double u, double v) { const double f=-2*kPi*v, w=kPi*mix(.12,.90,u), r=.056*std::pow(std::sin(w),.7)*(1+.05*std::cos(f*8)); return c+V{std::cos(f)*r,-std::cos(w)*.068,std::sin(f)*r}; },{0,1,0,1},{1,1,1}); for (int side:{-1,1}) a.lash(c+V{0,side*.060,0},{0,1,0},.026,.012); hold(right.bone); }
        if (g.guise==2) {      // a wide hat, a basket on the back with leaves in it
            const V crown=head+V{0,s*.90,-s*.07}, up=unit(V{0,1,-.10}), x{1,0,0}, z=cross(x,up); a.sheet(arbor::Thatch,0,fine(12),fine(40),[=](double u, double v) { const double f=2*kPi*v, r=mix(s*.98,.004,u)*(1+.03*std::sin(f*9)*(1-u)); return crown+up*(-s*.30+s*.62*std::pow(u,1.35)-.010*std::sin(f*2)*(1-u))+x*(std::cos(f)*r)+z*(std::sin(f)*r); },{0,1,0,1},{1,.93,.72}); lined(.006); hold(m.head);
            const V foot=over({0,heart.y-.10,heart.z},{0,0,-1},.085); const auto creel=[=](double u, double v) { const double f=2*kPi*v, r=.052+.022*u; return foot+V{std::cos(f)*r*1.15,.22*u-.02,std::sin(f)*r-.02*u}; }; a.sheet(arbor::Weave,0,fine(8),fine(18),creel,{0,.6,0,1},{.85,.68,.45}); lined(.005); for (double u:{.03,.98}) a.tube(arbor::Rope,1,[=](double t) { return creel(u,t); },[](double) { return .008; },.45,fine(20),4,V{.7,.52,.34});
            for (int i=0;i<(copy ? 7 : 16);++i) { const double f=i*2.4, w=.018+.006*(i%3), L=.10+.03*(i%4); const V p=foot+V{std::cos(f)*.035,.17,std::sin(f)*.03-.02}, o=unit(V{std::cos(f)*.6,1,std::sin(f)*.6}), side=unit(cross(o,V{.2,.1,1})); a.sheet(arbor::Leaf,i%4==0,4,3,[=](double u, double v) { return p+o*(L*u)-V{0,.05*u*u,0}+side*((v-.5)*2*w*std::sin(kPi*(.08+.9*u))); },{0,1,0,1},{1,1,1}); lined(.0008,.95); } hold(chest); }
        if (g.guise==3) {      // a branch still in leaf, a long string of painted seeds
            const V up=unit(V{-.04,1,.05}), end=grip+up*.42; a.pole(grip-up*(grip.y*.94),end,.0135,.010,copy ? 5 : 8,.016); for (int i=0;i<5;++i) { const double f=i*2.2; const V p=end-up*(.03*i), o=unit(V{std::cos(f),.9,std::sin(f)}), q=p+o*.13; a.pole(p,q,.005,.003,4,.01,false); for (int j=0;j<(copy ? 1 : 3);++j) { const V r=mix(p,q,.5+.25*j), w=unit(o+V{std::cos(f+j*2),.1,std::sin(f+j*2)}), side=unit(cross(w,V{0,1,.1})); a.sheet(arbor::Leaf,0,4,3,[=](double u, double v) { return r+w*(.085*u)-V{0,.03*u*u,0}+side*((v-.5)*.036*std::sin(kPi*(.08+.9*u))); },{0,1,0,1},{1,1,1}); lined(.0008,.95); } } hold(right.bone);
            const auto string=[&](double t) { const double f=2*kPi*t; return round({0,heart.y+.09-.10*std::pow(.5+.5*std::cos(f),1.5),0},{std::sin(f),0,std::cos(f)},s*.10+.012); }; const int n=copy==0 ? 40 : copy==1 ? 20 : 0; for (int i=0;i<n;++i) { const V p=string(double(i)/n); const double r=i%5==0 ? .0105 : .0065; const V c=i%5==0 ? V{.95,.42,.16} : i%2 ? V{.80,.76,.62} : V{.30,.36,.44}; a.sheet(arbor::End,0,5,7,[=](double u, double v) { const double w=kPi*mix(.03,.97,u), f=-2*kPi*v; return p+V{std::sin(w)*std::cos(f),-std::cos(w),std::sin(w)*std::sin(f)}*r; },{.3,.6,.3,.6},c); } hold(chest); }
        auto& all=b.copies[std::size_t(l)]; for (auto& q:a.all) all.push_back(std::move(q)); }
}
} // namespace aiverse::genesis::creature::folk
