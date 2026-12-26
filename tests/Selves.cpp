// No two of one people are copies (src/Selves.h, docs/selves.md): the same one is the same twice, ages fall out as the law of deaths leaves them, a child grows into a grown one, those of one
// house are more alike than strangers, a face is told among as many as one knows, and what a life adds is there.
#include "../src/Selves.h"
#include <cstdio>
#include <vector>
using namespace aiverse::genesis;
using selves::Self;

static int bad=0;
static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { std::printf("FAIL %s %.4f %.4f\n",what,a,b); ++bad; } }
static double mean(const std::vector<double>& v) { double s=0; for (double x:v) s+=x; return s/double(v.size()); }
static double spread(const std::vector<double>& v) { const double m=mean(v); double s=0; for (double x:v) s+=(x-m)*(x-m); return std::sqrt(s/double(v.size())); }
static double together(const std::vector<double>& a, const std::vector<double>& b) { const double x=mean(a), y=mean(b); double s=0; for (std::size_t i=0;i<a.size();++i) s+=(a[i]-x)*(b[i]-y); return s/double(a.size())/spread(a)/spread(b); }

int main() {
    kindred::Traits t; t.present=true; t.seed=42; t.lifeYears=68; t.grownYears=16; t.massKg=66; const auto p=selves::people(t,300); constexpr int n=4000;
    // Measured on those who live by their own hands: 57 of 100 live to 15, 36 to 45.
    check(std::fabs(selves::alive(15,68)-.57)<.03,"alive at 15",selves::alive(15,68)); check(std::fabs(selves::alive(45,68)-.36)<.03,"alive at 45",selves::alive(45,68)); check(selves::alive(45*2,68*2)==selves::alive(45,68),"a longer life is stretched alike");
    double last=0; for (int y=0;y<=16;++y) { const double h=selves::height(p,y); check(h>last,"a child grows",y,h); last=h; } check(std::fabs(last-1)<1e-6,"it ends as a grown one",last); check(selves::height(p,40)==selves::height(p,16),"and stays so");
    { auto dull=t; dull.headM=.08; const auto q=selves::people(dull,300); check(q.brain<p.brain && selves::height(q,5)/selves::height(p,5)>1.03,"a dear brain keeps a child small",selves::height(p,5),selves::height(q,5)); }
    const selves::Ages ages(p); int young=0, old=0; for (int i=0;i<n;++i) { const double a=ages.of(std::uint64_t(i)*977+5); check(a>0 && a<1.5*p.lifeYears,"an age",i,a); young+=a<13; old+=a>50; } check(young>old && old>n/20,"more children than old, and some old",young,old);

    std::vector<double> tall, jaw, dark, one, two, far; int scars=0, hunts=0; const auto who=[&](int i, double years, double risk=1, double work=.4) { return selves::self(p,{std::uint64_t(i)*31+1,std::uint64_t(i/2)+1,7,work,risk},years); };
    for (int i=0;i<n;++i) { const auto s=who(i,35); const auto again=who(i,35); check(s.on && s.size==again.size && s.face==again.face && s.scars==again.scars,"the same twice",i); tall.push_back(s.size); jaw.push_back(s.face[0]); dark.push_back(s.dark); scars+=s.scars; hunts+=who(i,35,3).scars; check(s.size>.8 && s.size<1.25 && s.scars<=6 && s.leg>.85 && s.leg<1.15 && s.head>.8 && s.head<1.3 && s.trunk>.7 && s.trunk<1.4,"nobody is a monster",i,s.size); }
    check(spread(tall)>.03 && spread(tall)<.05,"height as wide as in people",spread(tall)); check(std::fabs(together(jaw,tall))<.06 && std::fabs(together(jaw,dark))<.06,"measures of a face go their own ways",together(jaw,tall),together(jaw,dark)); check(scars>n/2 && hunts>2*scars,"wounds are more to who hunts",scars,hunts);
    for (int i=0;i+3<n;i+=2) { one.push_back(jaw[std::size_t(i)]); two.push_back(jaw[std::size_t(i+1)]); far.push_back(jaw[std::size_t(i+2)]); } const double kin=together(one,two), strange=together(one,far); check(kin>.14 && kin<.32,"brothers share half of what is inherited",kin); check(std::fabs(strange)<.07,"strangers nothing",strange);
    // A town has a mean face of its own, the more the smaller it is.
    const auto towns=[&](double heads) { const auto q=selves::people(t,heads); std::vector<double> v; for (int k=0;k<300;++k) { double s=0; for (int i=0;i<60;++i) s+=selves::self(q,{std::uint64_t(k*1000+i),std::uint64_t(k*1000+i),std::uint64_t(k+1),.4,1},35).face[1]; v.push_back(s/60); } return spread(v); }; const double small=towns(20), large=towns(100000); check(small>1.3*large,"a village has a face of its own",small,large);
    // Who must tell many apart differs more; nobody looks at faces in the dark or in a house of one mother.
    { auto q=p; q.knows=1500; check(selves::faces(q)>selves::faces(p),"more to know, more to tell by",selves::faces(q)); q=p; q.sees=false; check(selves::faces(q)<selves::faces(p),"the blind do not look",selves::faces(q)); q=p; q.oneMother=true; check(selves::faces(q)<selves::faces(p),"nor does a hive",selves::faces(q)); }
    std::vector<double> smith, scholar, fed, lean, grey, fair; for (int i=0;i<600;++i) { smith.push_back(who(i,35,1,1).arms); scholar.push_back(who(i,35,1,0).arms); auto q=p; q.plenty=1; fed.push_back(selves::self(q,{std::uint64_t(i),1,1,.4,1},35).trunk); q.plenty=0; lean.push_back(selves::self(q,{std::uint64_t(i),1,1,.4,1},35).trunk); grey.push_back(who(i,66).grey); fair.push_back(who(i,20).grey); }
    check(mean(smith)>mean(scholar)*1.05,"work thickens an arm",mean(smith),mean(scholar)); check(mean(fed)>mean(lean)*1.05,"plenty a trunk",mean(fed),mean(lean)); check(mean(grey)>.3 && mean(fair)<.02,"hair turns with age",mean(grey),mean(fair));
    { const auto child=selves::self(p,{5,5,1,.4,1},5,selves::kChild), grown=selves::self(p,{5,5,1,.4,1},30); check(child.size<.8*grown.size,"a child is small",child.size,grown.size); check(selves::self(p,{5,5,1,.4,1},5).head>grown.head*1.05,"and its head is large for it"); }
    { auto q=p; q.oneMother=true; q.work={.62,.13,.24}; int w[3]{}; for (int i=0;i<n;++i) ++w[selves::work(q,std::uint64_t(i))]; check(w[0]>w[2] && w[2]>w[1] && w[1]>n/12,"who digs, guards, nurses",w[0],w[1]); }
    { const auto c=selves::through(.2,0); check(c[0]>c[1] && c[1]>c[2] && c[0]<1,"melanin takes blue first",c[0],c[2]); }
    for (double life:{12.,68.,900.}) for (double kg:{2.,66.,900.}) for (double head:{.05,.23,.9}) { auto q=t; q.lifeYears=life; q.grownYears=life*.3; q.massKg=kg; q.headM=head; const auto e=selves::people(q,50); const selves::Ages a(e); for (int i=0;i<40;++i) { const double y=a.of(std::uint64_t(i)); const auto s=selves::self(e,{std::uint64_t(i),1,1,.5,2},y); check(std::isfinite(s.size) && s.size>.4 && s.size<1.2 && std::isfinite(s.head) && std::isfinite(s.face[5]),"any people",life,s.size); } }
    std::printf("%d of 68 years: height %.3f, faces %.3f (%.3f would do for 1500), brothers %.2f, scars %.2f, who hunts %.2f; %.0f%% under 13, %.0f%% over 50\n",n,spread(tall),spread(jaw),[&] { auto q=p; q.knows=1500; return selves::faces(q); }(),kin,scars/double(n),hunts/double(n),100.*young/n,100.*old/n);
    std::puts(bad ? "failed" : "ok"); return bad!=0;
}
