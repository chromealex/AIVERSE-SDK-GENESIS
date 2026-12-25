// Whether a people likes a house as a whole (src/Liking.h): a face tells shapes apart however they are turned and whatever their size, what is wanted follows the style, a house like the
// parents' is dearer than one like the strangers', one mind does not care, crowns bear nothing, close no door and pay for themselves, and the same numbers give the same.
//   liking out.txt      writes what both numeric modes must agree on
#include "Liking.h"
#include <cstdio>
#include <fstream>

using namespace aiverse::genesis;
namespace {
int bad=0; void check(bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what.c_str()); } }
constexpr std::uint8_t kCob=std::uint8_t(int(fabric::Kind::Cob)+1);
/// A hollow thing of a distance, with a door towards -y if asked for.
template<class F> liking::Mass thing(double c, double L, double H, bool door, F f) {
    liking::Mass m; const int n=int(L/c)+2; m.make(c,-n*c/2,-n*c/2,-c,n,n,int(H/c)+3); for (int k=1;k<m.nz;++k) for (int j=0;j<n;++j) for (int i=0;i<n;++i) { const double x=m.x(i), y=m.y(j), z=m.z(k), d=f(x,y,z); auto& q=m.cells[m.at(i,j,k)]; if (d>0) continue; q=d>-1.6*c ? liking::Cell{kCob,255,std::uint16_t(k)} : liking::Cell{0,std::uint8_t(liking::Air::Room),0}; if (door && std::fabs(x)<.5 && y<0 && z<1.9) q={0,std::uint8_t(liking::Air::Way),0}; } return m;
}
double len(double x, double y, double z=0) { return std::sqrt(x*x+y*y+z*z); }
double box(double x, double y, double z, double a, double b, double h) { return std::max({std::fabs(x)-a,std::fabs(y)-b,z-h}); }
kindred::Traits body(std::uint64_t seed) { kindred::Traits t; t.present=t.settled=true; t.seed=seed; t.band=40; return t; }
taste::Folk folk(taste::Kin k, std::uint64_t seed=5) { return taste::folk(body(seed),k,{}); }
}
int main(int argc, char** argv) {
    using namespace liking; std::string told; const auto put=[&](double v) { char b[40]; std::snprintf(b,sizeof b,"%.17g ",v); told+=b; };
    const auto cube=thing(.15,11,5,true,[](double x, double y, double z) { return box(x,y,z,4,3,3); }), turned=thing(.15,13,5,false,[](double x, double y, double z) { return box(.866*x+.5*y,.866*y-.5*x,z,4,3,3); }), dome=thing(.15,10,5,true,[](double x, double y, double z) { return len(x,y,z)-4; }), small=thing(.075,5,2.5,false,[](double x, double y, double z) { return len(x,y,z)-2; });
    const auto cone=thing(.15,9,8,false,[](double x, double y, double z) { return len(x,y)-3.5*(1-z/7); }), cup=thing(.15,11,7,false,[](double x, double y, double z) { return std::max(len(x,y)-1-3.5*z*z/36,z-6); }), three=thing(.15,13,4,false,[](double x, double y, double z) { return std::min({len(x-4,y,z),len(x,y,z),len(x+4,y,z)})-2.2; }), discs=thing(.15,10,11,false,[](double x, double y, double z) { return std::min(len(x,y)-1,std::max({len(x,y)-4,std::fabs(z-2.2)-.4,-1e9})); });
    const auto fc=face(cube), ft=face(turned), fd=face(dome), fs=face(small), fk=face(cone), fu=face(cup), f3=face(three), fr=face(discs);
    check(fc.any && fc.curve<.2 && ft.curve<.25,"a box is straight, however it is turned"); check(fd.curve>.6,"a dome is bent"); check(fd.turn>.9 && fc.turn<.8 && fc.mirror>.9,"round is the same from all sides, a box in the mirror"); check(fk.flare<-.7 && fu.flare>.5 && std::fabs(fc.flare)<.15,"what runs to a point, what opens, what stands straight"); check(fk.point>.8 && fc.point<.2,"sharp and blunt"); check(f3.tops==3 && fd.tops==1,"tops are counted"); check(f3.rhythm>fd.rhythm,"what comes again is seen"); check(fr.hang>.6 && fc.hang<.05,"what has air under it"); check(std::fabs(fd.curve-fs.curve)<.15 && std::fabs(fd.slim-fs.slim)<.15,"size does not count");
    check(alike(fd,fd)==1 && alike(fd,fs)>.8 && alike(fc,ft)>.7 && alike(fd,fu)<.3 && alike(fc,fd)<.55,"likeness"); check(!face(Mass{}).any,"nothing has no face"); for (const auto* f:{&fc,&fd,&fk,&fu,&f3,&fr}) for (double v:{f->curve,f->slim,f->mirror,f->turn,f->flare,f->hang,f->point,f->rhythm,f->open,f->skinM2}) { put(v); check(std::isfinite(v),"numbers"); }
    // What is wanted.
    auto t=taste::folk(body(5),taste::Kin::Crested,{}); auto a=liking::taste(t,t.innate); a.stuff=stuffs({}); auto curved=a, straight=a; curved.style.trait[taste::Curve]=1; straight.style.trait[taste::Curve]=0; check(liked(curved,fd)-liked(curved,fc)>liked(straight,fd)-liked(straight,fc),"round for those who like it round"); auto opens=a, closes=a; opens.style.shape[taste::Flare]=1; closes.style.shape[taste::Flare]=0; check(liked(opens,fu)>liked(closes,fu) && liked(opens,fk)<liked(closes,fk),"a funnel for those who like it open");
    for (std::uint64_t s=1;s<40;++s) for (auto k:{taste::Kin::Furred,taste::Kin::Crested,taste::Kin::Plumed}) { const auto f=folk(k,s); auto q=liking::taste(f,f.innate); q.stuff=a.stuff; for (const auto* h:{&fc,&fd,&fk,&fu}) { const double v=liked(q,*h); check(v>=-1 && v<=1,"from -1 to 1"); if (s<4) put(v); } }
    // One's own.
    auto ours=a, theirs=a; ours.own={fd}; theirs.others={fd}; check(liked(ours,fd)>liked(a,fd) && liked(theirs,fd)<liked(a,fd),"like the parents' is dear, like the strangers' is not"); check(liked(ours,fs)-liked(a,fs)>liked(ours,fu)-liked(a,fu),"what looks like it is dear too"); check(!why(ours,fd).empty(),"it says why");
    // One mind.
    { auto f=folk(taste::Kin::Hived); const auto h=liking::taste(f,f.innate); check(liked(h,fd)==0 && gives(h,.5,300)==0 && crowns(h,dome,1.7,1e4,gives(h,.5,1)).empty() && coat(h,fd,{},{}).hours==0,"one mind does not care"); } check(gives(a,.25,.1)>0 && gives(a,.25,.5)>gives(a,.25,.1) && gives(a,1,1e9)<=.8,"who has more to spare gives more, within bounds");
    { auto blind=a; blind.folk.senses.cones=0; const auto p=parts(blind,fd); check(p[Colour]==0 && p[Shine]==0 && p[Line]!=0 && std::isfinite(liked(blind,fd)),"who has no eyes asks for no colour"); }
    // Crowns: nothing of the house goes, no way in is closed, all of it holds on to the house.
    for (auto way:{Crown::Ribs,Crown::Funnel,Crown::Rings,Crown::Horns}) { const Crown w{way,way==Crown::Rings ? 2 : 6,1,1.5,way==Crown::Ribs ? .05 : .4}; double kg=0, again=0; const auto m=crowned(dome,w,1.7,kg); const auto n=crowned(dome,w,1.7,again); check(kg>50 && kg<60000,"there is more of it: "+std::to_string(kg)); check(kg==again && m.packed()==n.packed(),"the same again"); const int out=int((dome.x0-m.x0)/m.cell+.5); bool same=true, open=true; for (int k=0;k<dome.nz;++k) for (int j=0;j<dome.ny;++j) for (int i=0;i<dome.nx;++i) { const auto q=dome.get(i,j,k), p=m.get(i+out,j+out,k); if (q.stuff || q.fill) same&=q.stuff==p.stuff && q.fill==p.fill; if (std::fabs(dome.x(i))<.3 && dome.y(j)<-3.9 && dome.y(j)>-4.4 && dome.z(k)<1.5) open&=!p.stuff || q.stuff; } check(same,"the house stays as it was"); check(open,"the door stays free"); check(std::fabs(face(m).slim-fd.slim)+std::fabs(face(m).flare-fd.flare)+std::fabs(face(m).hang-fd.hang)+std::fabs(face(m).rhythm-fd.rhythm)+std::fabs(face(m).crowd-fd.crowd)>.15,"and looks different"); put(kg); }
    { const double k=gives(a,.25,.2), use=12000, was=liked(a,fd); const auto some=crowns(a,dome,1.7,use,k,1.2); check(some.size()<=4,"a few"); for (const auto& c:some) { check(c.hours>0 && c.liked>was-.1 && c.mass.good(),"liked and sound"); put(c.hours); put(c.liked); } check(crowns(a,dome,1.7,1,k).empty(),"no crown on what is worth nothing"); }
    { const Mass r=coarser(dome,.4); double x=0, y=0; for (const auto& q:dome.cells) x+=q.stuff ? q.fill*std::pow(dome.cell,3) : 0; for (const auto& q:r.cells) y+=q.stuff ? q.fill*std::pow(r.cell,3) : 0; check(r.good() && std::fabs(y/x-1)<.1,"wider cells hold as much matter"); }
    // Colour.
    { taste::Palette p; p[0]={"hematite",{"гематит","hematite"},{.30,.045,.03},.9,0}; p[2]={"chalk",{"мел","chalk"},{.76,.73,.66},.8,0}; const auto poor=coat(a,fd,p,{5,.00001,23,1}), rich=coat(a,fd,p,{5,5,23,1,.6}); check(poor.body<0 && poor.top<0 && poor.hours==0,"the poor do not paint"); check((rich.body>=0 || rich.top>=0) && rich.hours>0,"the rich do"); put(rich.liked); put(rich.hours); }
    // Of wicker instead of clay: the same outline, a tenth of the weight.
    { const Crown w{Crown::Funnel,6,1,1.5,.4}; double clay=0, wicker=0; crowned(dome,w,1.7,clay); const auto m=crowned(dome,w,1.7,wicker,std::uint8_t(int(fabric::Kind::Woven)+1)); check(wicker>0 && wicker<.2*clay && airy(fabric::Kind::Woven) && !airy(fabric::Kind::Cob),"light crowns"); check(alike(face(crowned(dome,w,1.7,clay)),face(m))>.6,"look nearly the same"); put(wicker); }
    if (argc>1) std::ofstream(argv[1])<<told; std::printf("%s\n",bad ? "FAILED" : "ok"); return bad!=0;
}
