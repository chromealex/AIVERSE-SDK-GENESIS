// Two suns of one planet without a picture (Suns.h, docs/film-planets.md): where they stand, whether the planet stays with them, and whether the
// words of the air for several suns still fit the air for one. The numbers are those of film-tatooine in examples/site/films/systems.json.
#include "Air.h"
#include "Space.h"
#include <cstdio>
#include <cstdlib>

using namespace genesis::world;
static void must(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"suns: %s\n",what); std::exit(1); } }
static constexpr double AU=149597870700., G=2.9591220828e-4;             // au3 a day2 of the Sun's mass
static constexpr double kFirst=.98, kSecond=.80, kApart=.12, kOval=.05, kYear=304;

/// How far a planet that starts on a circle of `au` strays from it in so many years: the least and the greatest distance to the middle, as shares.
static void wander(double au, double years, double& least, double& most) {
    const double mass=kFirst+kSecond, n=std::sqrt(G*mass/(kApart*kApart*kApart)), step=2*genesis::planet::kPi/n/80; double x=au, y=0, u=0, v=std::sqrt(G*mass/au); least=most=1;
    Body pair; pair.a=kApart; pair.e=kOval; pair.n=n; pair.p={1,0,0}; pair.q={0,1,0};
    const auto pull=[&](double t, double& ax, double& ay) {
        const Vec d=Space::ellipse(pair,t); ax=ay=0;
        for (int k=0;k<2;++k) { const double s=k ? kFirst/mass : -kSecond/mass, m=k ? kSecond : kFirst, dx=d.x*s-x, dy=d.y*s-y, r=std::sqrt(dx*dx+dy*dy), f=G*m/(r*r*r); ax+=f*dx; ay+=f*dy; } };
    double ax, ay; pull(0,ax,ay);
    for (long i=1, all=long(years*365.25/step);i<=all;++i) {             // leapfrog: keeps the energy for good
        u+=ax*step/2; v+=ay*step/2; x+=u*step; y+=v*step; pull(double(i)*step,ax,ay); u+=ax*step/2; v+=ay*step/2;
        const double r=std::hypot(x,y)/au; least=std::min(least,r); most=std::max(most,r); if (r>5) return;
    }
}

int main() {
    // The tree of bodies: the first star, the second round it, the planet round the point between them.
    const double mass=kFirst+kSecond, days=2*genesis::planet::kPi/std::sqrt(G*mass/(kApart*kApart*kApart)), au=std::cbrt(G*mass*std::pow(kYear/(2*genesis::planet::kPi),2));
    Space s; Body a, b, p; const Vec px{std::cos(.7),0,std::sin(.7)}, qx{-std::sin(.7),0,std::cos(.7)};
    b.look=Body::Star; b.parent=0; b.a=kApart*AU; b.e=kOval; b.m0=2.3; b.n=2*genesis::planet::kPi/days; b.p=px; b.q=qx; b.more=true;
    a=b; a.parent=-1; a.more=false; a.paired=true; a.a=b.a*kSecond/mass; a.p=px*-1; a.q=qx*-1; a.at={3e20,1e20,2e20};
    p.look=Body::Globe; p.parent=0; p.a=au*AU; p.e=.02; p.n=2*genesis::planet::kPi/kYear; p.p={1,0,0}; p.q={0,0,1}; p.round=true;
    s.bodies={a,b,p};
    double widest=0, nearest=1e9, farthest=0;
    for (double t=0;t<3*kYear;t+=.37) {
        const double jd=s.epoch+t; const Vec one=s.from(2,0,jd), two=s.from(2,1,jd), mid=one*(kFirst/mass)+two*(kSecond/mass);
        const double r=length(mid)/p.a; must(r>.979 && r<1.021,"the planet keeps to the point between the suns");
        const double d=length(two-one)/AU; must(d>kApart*(1-kOval)-1e-6 && d<kApart*(1+kOval)+1e-6,"the suns keep to each other");
        widest=std::max(widest,std::acos(dot(one,two)/length(one)/length(two))*180/genesis::planet::kPi); nearest=std::min(nearest,length(one)/AU); farthest=std::max(farthest,length(one)/AU);
    }
    must(widest>5.5 && widest<7.5,"how far apart they stand in the sky"); must(farthest-nearest>.08,"the first sun goes round too");
    // It stays: thousands of years at its place, not three hundred at twice the distance between the suns. Between them lies the edge of Holman and Wiegert (1999).
    double least, most; wander(au,3000,least,most); must(least>.93 && most<1.07,"the orbit holds"); const double held=std::max(1-least,most-1);
    wander(kApart*1.9,300,least,most); must(most>1.5 || least<.5,"too near, it does not");
    const double mu=kSecond/mass, e=kOval, edge=kApart*(1.60+5.10*e-2.22*e*e+4.12*mu-4.27*e*mu-5.09*mu*mu+4.61*e*e*mu*mu); must(edge>.29 && edge<.33 && au>3*edge,"three times farther than the edge");
    // The words of the air.
    Suns::many=0; const std::string plain=airGlsl(1); must(plain.find("aMore")==std::string::npos,"a world with one sun pays nothing");
    must(sunsShade("1.").empty(),"nor for shadows");
    Suns::many=2; const std::string more=airGlsl(1); must(more.find("#error")==std::string::npos && more.find("moreSun(")!=std::string::npos,"the air for several suns fits the air for one");
    must(sunsShade("1.").find("moreShade1")!=std::string::npos,"shadows of the third"); Suns::many=0; must(airGlsl(1)==plain,"and back");
    std::printf("suns: %.4f days round each other, %.2f degrees apart at most, orbit %.4f au within %.1f %% for 3000 years, edge %.3f au\n",days,widest,au,held*100,edge);
}
