// The weather of planets (examples/planet/Weather.h, DustFront.h): what falls where, how fast, and that nothing falls out of a clear sky.
#include "../examples/planet/DustFront.h"
#include <cstdio>
#include <cstdlib>
using namespace genesis::planet;
static void check(bool good, const char* what, double x=0) { if (!good) { std::fprintf(stderr,"%s: %g\n",what,x); std::exit(1); } }
static bool near(double x, double want, double share) { return std::fabs(x/want-1)<share; }

int main() {
    using R=WeatherRules;
    const auto earth=Clime::of("earth",101325,9.80665,990,-19,36,15), mars=Clime::of("mars",636,3.71,0,-120,0,-63), titan=Clime::of("titan",146700,1.352,0,0,1,-179), venus=Clime::of("venus",9.2e6,8.87,0,437,497,464);
    check(earth.kind==Clime::Water,"Earth"); check(mars.kind==Clime::Dust,"Mars"); check(titan.kind==Clime::Methane,"Titan"); check(venus.kind==Clime::Acid,"Venus");
    check(Clime::of("triton",1.4,.779,0,-236,-234,-235).kind==Clime::None,"Triton has no weather"); check(Clime::of("moon",0,1.62,0,-170,120,-20).kind==Clime::None,"nor the Moon");
    check(Clime::of("kepler-x",2e5,12,900,-10,40,18).kind==Clime::Water,"a wet planet of the catalogue"); check(Clime::of("kepler-y",1e4,9,2,-10,60,18).kind==Clime::Dust,"a dry one");
    check(near(earth.density,1.22,.03),"air of the Earth",earth.density); check(near(titan.density,5.4,.05),"air of Titan",titan.density); check(near(mars.density,.016,.1),"air of Mars",mars.density);
    // Gunn and Kinzer (1949): 1, 2 and 5 mm fall at 4.03, 6.49 and 9.09 m/s. Titan's drops, up to 9.5 mm, at 1.6 (Lorenz 1993).
    const auto drop=[](double mm) { auto a=physis::weatherAirPreset(physis::WeatherAirKind::Water); a.dropMillimetres=fixed(mm); return physis::dropTerminalSpeed(a).toDouble(); };
    check(near(drop(1),4.03,.08),"1 mm",drop(1)); check(near(drop(2),6.49,.08),"2 mm",drop(2)); check(near(drop(5),9.09,.10),"5 mm",drop(5));
    auto big=titan.air; big.dropMillimetres=fixed(9.5); const double slow=physis::dropTerminalSpeed(big).toDouble(); check(near(slow,1.6,.25),"methane",slow);
    check(near(R::fallSpeed(earth,0),6.6,.08),"rain of the Earth",R::fallSpeed(earth,0)); check(R::fallSpeed(titan,0)<2 && R::fallSpeed(titan,0)>.8,"rain of Titan",R::fallSpeed(titan,0)); check(R::fallSpeed(venus,0)<1.5,"drizzle of Venus",R::fallSpeed(venus,0));
    check(near(R::rate(earth,1),40,.01) && near(R::rate(earth,.3),2.83,.03) && R::rate(earth,0)==0,"millimetres an hour",R::rate(earth,.3));
    check(near(R::fallSpeed(earth,1),1.1,.02),"a flake",R::fallSpeed(earth,1));
    // The acid of Venus: thick in its layer, thinner under it, gone below 31 km and at the ground; what one sees through it is measured.
    const auto& v=venus.showers; check(v.virga() && near(3.912/v.loss(49500),1200,.02),"sight in the clouds of Venus",3.912/v.loss(49500)); const auto past=[&](const Clime& c, Wish w, double high) { auto q=R::at(c,w,-9,0,464,0,0); shower(c,w,high,q); return q; };
    check(past(venus,Wish::Real,48000).fall>.4 && past(venus,Wish::Real,40000).fall>.03 && past(venus,Wish::Real,40000).fall<past(venus,Wish::Real,46000).fall,"acid under its clouds",past(venus,Wish::Real,40000).fall);
    check(past(venus,Wish::Real,31000).fall==0 && past(venus,Wish::Real,0).fall==0 && past(venus,Wish::Real,70000).fall==0 && v.loss(2)==0,"none at the ground"); check(past(venus,Wish::Real,48000).speed<.05,"drops that small hang in the air",past(venus,Wish::Real,48000).speed);
    // Others bring theirs along: ammonia that reaches the ground, water that does not, water that does and so falls from the clouds one sees, and none at all.
    Showers own; own.of=Showers::Ammonia; own.baseM=3000; own.topM=9000; own.dropMm=2; const auto cold=Clime::of("made",3e5,12,0,-80,-40,-60,&own); check(cold.kind==Clime::Other && past(cold,Wish::Real,2).fall>.5 && past(cold,Wish::Clear,2).fall==0 && past(cold,Wish::Real,2).speed>1,"ammonia",past(cold,Wish::Real,2).speed);
    { Showers mist=own; mist.of=Showers::Acid; mist.dropMm=.008; const auto sour=Clime::of("made",1.1e6,14,0,220,240,200,&mist); const auto q=past(sour,Wish::Real,2); check(q.fall>.5 && q.mmh>0 && q.mmh<1,"a mist of acid gives little",q.mmh); }
    own.of=Showers::CarbonDioxide; own.frozen=true; const auto ice=Clime::of("made",2e4,4,0,-140,-90,-120,&own); check(past(ice,Wish::Real,2).snow==1 && past(ice,Wish::Real,2).fall>.5,"dry ice"); own.frozen=false;
    own.of=Showers::Water; own.endM=1500; const auto parched=Clime::of("made",9e4,9,5,10,50,30,&own); check(past(parched,Wish::Real,2500).fall>0 && past(parched,Wish::Real,1000).fall==0,"water that dries up"); own.endM=0; check(!Clime::of("made",9e4,9,900,10,30,20,&own).showers.any(),"rain from the clouds one sees"); const Showers no; check(!Clime::of("venus",9.2e6,8.87,0,437,497,464,&no).showers.any(),"none");
    double was=0; for (double h=29000;h<62000;h+=50) { check(h==29000 || std::fabs(v.loss(h)-was)<3.912/1200*.16,"no step in the haze",h); was=v.loss(h); }
    // Nothing out of a clear sky, whatever is wished; a chosen rain waits for its cloud.
    for (int w=0;w<=int(Wish::Tornado);++w) { check(R::at(earth,Wish(w),-.4,.6,15,0,0).fall==0,"a clear sky",w); check(R::at(earth,Wish(w),-9,0,15,0,0).fall==0,"an unknown sky",w); }
    check(R::at(earth,Wish::Real,.28,.3,15,0,0).fall==0,"a thin cloud"); const auto wet=R::at(earth,Wish::Real,1.4,.8,15,0,0); check(wet.fall>.95 && wet.snow==0 && wet.mmh>30 && wet.storm>.1,"a tower",wet.storm);
    const auto snow=R::at(earth,Wish::Fall,1,.4,-6,0,0); check(snow.snow==1 && snow.speed<1.5 && snow.storm==0,"snow below zero",snow.speed); check(R::at(earth,Wish::Fall,1,.4,8,0,0).snow==0,"rain above");
    check(R::at(earth,Wish::Clear,1.5,.9,15,0,0).fall==0,"a chosen clear day");
    const auto thunder=R::at(earth,Wish::Storm,1.6,.95,20,0,0); check(thunder.storm>.9 && thunder.wind>14,"thunder",thunder.wind);
    check(R::at(mars,Wish::Storm,1,1,-60,0,0).fall==0,"no rain on Mars"); check(R::at(mars,Wish::Dust,0,0,-60,0,0).dust==1,"dust of Mars"); check(R::at(titan,Wish::Real,0,0,-179,0,0).fall==0,"years pass between the rains of Titan"); check(R::at(titan,Wish::Fall,-9,0,-179,0,0).fall>0,"methane");
    // A dry world with storms of sand: dust blows under a storm and nowhere else, a chosen one only where its body is.
    auto sands=Clime::of("film-arrakis",95000,8.69,0,-46,46,26); check(sands.kind==Clime::Dust,"a dry world"); sands.storms=true;
    check(R::at(sands,Wish::Real,-.5,0,30,0,0).dust==0 && R::at(sands,Wish::Dust,-.6,0,30,0,0,0).dust==0,"a clear sky over sand"); const auto wall=R::at(sands,Wish::Real,1,.8,30,0,0); check(wall.dust==1 && near(wall.wind,28,.01),"under a storm of sand",wall.wind);
    check(R::at(sands,Wish::Dust,1.2,.8,30,0,0).dust==1 && R::at(sands,Wish::Clear,1,.8,30,0,0).dust==0,"a chosen storm of sand");
    // A storm called before an eye stands where it is told, comes at its speed, and stays when the eye goes: no dust outside, all of it inside, on a small planet as on a large one.
    for (const double radius:{3389.5e3,5.861e6}) {
        const Vec eye=direction(10,-121), look=direction(10,-120)-eye; auto f=DustFront::before(eye,look,8500,radius,5000,28); for (int i=0;i<50;++i) f.step(.1); f.age=0;
        const auto along=[&](double m) { const Vec to=normalize(look-eye*dot(look,eye)); return normalize(eye*std::cos(m/radius)+to*std::sin(m/radius)); };
        const double foot=f.inside(eye); check(near(foot,-8500+140,.05),"the foot of the wall",foot); check(f.share(eye,2)==0 && f.share(along(1.2e4),2)==1 && f.share(along(1.2e4),6000)==0,"dust inside, none outside or above",f.share(along(1.2e4),2));
        const Vec stood=f.at; for (int i=0;i<600;++i) f.step(.1); check(near(f.inside(eye)-foot,60*28,.05) && near(length(f.at-stood)*radius,60*28,.01),"it comes nearer",f.inside(eye)-foot);
        check(f.inside(direction(-10,60))<-1e6 && f.share(direction(-10,60),2)==0 && f.on,"far round the planet"); check(std::fabs(dot(f.at,f.way))<1e-9,"it goes along the ground");
        // The star behind it: its shade lies before the wall, and none on the side of the star.
        const Vec to=normalize(look-eye*dot(look,eye)); check(f.lit(along(5500),2,normalize(eye*.35+to))<.05 && f.lit(along(5500),2,normalize(eye*.35-to))==1 && f.lit(along(-3e5),2,normalize(eye*.35+to))==1,"its shade",f.lit(along(5500),2,normalize(eye*.35+to)));
        // Without a jump at any place along the edge.
        double was=0; for (int i=0;i<2000;++i) { const double y=f.inside(normalize(f.at+f.side()*(i*150/radius)+f.way*(f.deep*.8/radius))); check(!i || std::fabs(y-was)<700,"an even edge",y-was); was=y; }
        f.end(); for (int i=0;i<60;++i) f.step(.1); check(!f.on && f.share(along(1.2e4),2)==0,"it settles");
    }
    check(near(DustFront::tallOf(9.81),2500,1e-9) && DustFront::tallOf(3.71)>6000,"higher where things weigh less",DustFront::tallOf(3.71));
    // One sees 2 to 3 km through a strong rain, 150 m through fog; the share that is left falls with more of it.
    check(near(3.912/R::thickRain(10),2500,.2),"sight in the rain",3.912/R::thickRain(10)); check(near(3.912/R::thickFog(1),150,1e-3),"sight in fog",3.912/R::thickFog(1)); check(R::thickSnow(2)>5*R::thickRain(2),"snow hides more");
    check(R::marsHaze(90)<.45 && R::marsHaze(240)>.9 && std::fabs(R::marsHaze(359.9)-R::marsHaze(0))<.01 && std::fabs(R::marsHaze(-30)-R::marsHaze(330))<1e-9,"dust by the season");
    // Fog: on some nights in some places, never at noon, never in a desert.
    int foggy=0, noon=0, desert=0; auto dry=earth; dry.rainMm=60;
    for (int d=0;d<4000;++d) { const Vec at=direction(-60+d%120,(d*37)%360-180); foggy+=R::fog(earth,at,2461000+d,-.05,true,0,8)>0; noon+=R::fog(earth,at,2461000+d,.8,true,0,8)>0; desert+=R::fog(dry,at,2461000+d,-.05,true,0,8)>0; }
    check(foggy>350 && foggy<650,"one night in eight",foggy); check(noon==0,"at noon",noon); check(desert==0,"in a desert",desert);
    // The ground gets wet within a quarter of a minute, dries, and comes to rest.
    Soaked g; const auto pass=[&](const Weather& w, int seconds) { for (int i=0;i<seconds*30;++i) g.step(w,1/30.); };
    pass(wet,15); check(g.wet>.8,"wet",g.wet); pass(Weather{},600); check(g.wet==0 && !g.step(Weather{},1/30.),"dry",g.wet);
    pass(snow,60); check(g.white>.3 && g.wet<.01,"white",g.white);
    std::puts("weather: rain only out of its cloud, drops at their measured speed, five kinds of air");
}
