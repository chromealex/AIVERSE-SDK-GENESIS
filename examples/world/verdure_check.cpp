// Life that spreads from a camp (planet/Verdure.h) on a plain with a river: what comes first, how fast, and where it stops.
//   verdure_check            the checks
//   verdure_check systems.json          and the real place on Edmunds: is the river still where the camp was put, on phones and on computers?
//   verdure_check systems.json out.ppm  and a map of 800 x 800 m after 5, 20, 60 and 150 years
#include "../planet/Imagine.h"
#include "../planet/Verdure.h"
#include "CampForm.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

using namespace genesis::planet;

namespace {
int bad=0; void need(bool ok, const char* what, double got) { std::printf("%s  %s: %.3g\n",ok ? "ok " : "BAD",what,got); bad+=!ok; }
/// Flat land that rises from a river 60 m wide, 150 m north of the camp.
struct Plain final : Surface {
    double radius() const override { return 6e6; }
    double sea() const override { return -1e4; }
    static double bank(Vec d) { return std::fabs(std::asin(d.y)*6e6-180); }
    double height(Vec d, double) const override { return std::clamp((bank(d)-30)*.025,-1.,12.); }
    double water(Vec d, double) const override { return bank(d)<30 ? 0 : -1e30; }
    void fill(const Tile& t, int n, double* h, Cover* c) const override { for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { const Vec d=t.at(double(i-1)/n,double(j-1)/n); h[j*(n+3)+i]=height(d,1); auto& q=c[j*(n+3)+i]; q={}; q.sand=200; q.color[0]=160; q.color[1]=135; q.color[2]=110; q.lake=bank(d)<30 ? 255 : 0; } }
};
/// The camp of the site (examples/site/films/systems.json) on the ground a page makes from the same numbers, 512 wide on a phone and 1024 else.
void edmunds(const char* file) {
    std::ifstream in(file,std::ios::binary); const std::string all{std::istreambuf_iterator<char>(in),{}}; const auto from=all.find("\"camp\":{"), numbers=all.find("\"numbers\":{",from); need(from!=std::string::npos && numbers!=std::string::npos,"a planet has a camp",double(from)); if (bad) return;
    const auto number=[&](const char* k) { return std::stod(all.substr(all.find(k,from)+std::string(k).size(),20)); }; const double lat=number("\"lat\":"), lon=number("\"lon\":"), turn=number("\"turn\":");
    std::size_t end=numbers+10; int deep=0; do { deep+=all[end]=='{' ? 1 : all[end]=='}' ? -1 : 0; ++end; } while (deep && end<all.size()); std::string own=all.substr(numbers+10,end-numbers-10);
    // JavaScript reads a number as a double and writes the shortest one that means the same.
    if (const auto s=own.find("\"seed\":"); own[s+7]!='"') { const auto e=own.find(',',s); char q[40]; const double seed=std::stod(own.substr(s+7,e-s-7)); for (int n=15;n<18;++n) { std::snprintf(q,sizeof q,"%.*e",n-1,seed); if (std::stod(q)==seed) break; } std::snprintf(q,sizeof q,"%.0f",seed); std::string t=q; int keep=1; for (;keep<18;++keep) { std::string u=t; const char d=u[std::size_t(keep)]; for (std::size_t i=std::size_t(keep);i<u.size();++i) u[i]='0'; if (d>='5') { std::size_t i=std::size_t(keep); while (i-->0) { if (u[i]!='9') { ++u[i]; break; } u[i]='0'; } } if (std::stod(u)==seed) { t=u; break; } } own.replace(s+7,e-s-7,t); }
    for (const int width:{512,1024}) {
        const auto made=imagine(own,width); need(!made.globe.empty(),"the numbers make a planet",width); if (made.globe.empty()) return; const auto four=[](const std::vector<std::uint8_t>& p) { std::vector<std::uint8_t> q; for (std::size_t i=0;i+2<p.size();i+=3) q.insert(q.end(),{p[i],p[i+1],p[i+2],255}); return q; }; const auto life=four(made.life), soil=four(made.ground);
        std::string globe=made.globe; globe.insert(globe.find('{')+1,all.substr(from,all.find('}',from)+1-from)+","); const auto s=open({globe,width,width/2,made.relief.data(),{width/2,width/4,life.data()},{width/2,width/4,soil.data()},{},{}}); const auto* g=verdureOf(s.get()); need(g!=nullptr,"life may spread there",width); if (!g) return;
        need(g->water()>80 && g->water()<200,"metres from the camp to its river",g->water()); double low=1e9, high=-1e9; for (int a=0;a<24;++a) for (const double r:{0.,20.,40.,60.}) { const double h=s->height(g->place(r*std::cos(a*kPi/12),r*std::sin(a*kPi/12)),1); low=std::min(low,h); high=std::max(high,h); } need(high-low<4,"the yard is level, metres",high-low);
        double wall=0; for (int a=0;a<24;++a) for (const double r:{1000.,2000.,3000.}) wall=std::max(wall,s->height(g->place(r*std::cos(a*kPi/12),r*std::sin(a*kPi/12)),20)-low); need(wall>500,"walls of the canyon, metres",wall);
        // The rivers of the wide canyons round it (planet/Regions.h): two points a centimetre apart on a bank are as high, no spikes stand there. A wall is steep too, so only places by the water count.
        const Vec there=direction(-14.52541,62.0339), east=normalize(cross({0,1,0},there)), north=cross(there,east); const double R=s->radius(); std::vector<Vec> wet; const auto beside=[&](Vec d, double x, double y) { return normalize(d+east*(x/R)+north*(y/R)); };
        for (int j=-40;j<=40;++j) for (int i=-40;i<=40;++i) if (const Vec d=beside(there,i*50.,j*50.); s->water(d,1)>s->sea()+1) wet.push_back(d);
        if (width==1024) need(wet.size()>5,"places in a river near 15 S, 62 E",double(wet.size())); double leap=0; int shores=0;
        for (std::size_t k=0;k<wet.size();k+=std::max<std::size_t>(wet.size()/40,1)) for (int i=0;i<150;++i) { const double a=i*2.4, r=i*.8; const Vec d=beside(wet[k],r*std::cos(a),r*std::sin(a)); const double h=s->height(d,.01), level=s->water(wet[k],.01); if (std::fabs(h-level)>2) continue;
            ++shores; leap=std::max({leap,std::fabs(s->height(beside(d,.01,0),.01)-h),std::fabs(s->height(beside(d,0,.01),.01)-h)}); }
        if (shores) need(leap<.05,"metres between two points of a bank a centimetre apart",leap);
        const auto to=g->toWater(); double near=1e9; for (const auto& p:genesis::world::camp::plan(turn,lat>=0 ? -1 : 1)) for (int k=0;k<g->fields(200);++k) { const auto f=g->field(k); const double x=p.x-f[0], y=p.y-f[1]; near=std::min(near,std::max(std::fabs(x*to[0]+y*to[1])-Verdure::kWide/2,std::fabs(y*to[0]-x*to[1])-Verdure::kLong/2)); } need(near>8,"metres between the things of the camp and the fields",near); need(g->fields(100)>=20,"fields a hundred years after",g->fields(100));
    }
}
}

int main(int count, char** v) {
    auto s=Verdure::over(std::make_unique<Plain>(),0,20,124); auto* g=verdureOf(s.get()); if (!g) return 1;
    need(std::fabs(g->water()-150)<12,"metres to the river",g->water());
    struct Sum { double crust=0, lichen=0, moss=0, grass=0, crop=0; };      // hectares
    const auto sum=[&](double t) { g->years(t); Sum o; for (double y=-1000;y<150;y+=5) for (double x=-1000;x<1000;x+=5) { const auto l=g->at(x,y,.03,5); const double a=25/1e4; o.crust+=l.crust*a; o.lichen+=l.lichen*a; o.moss+=l.moss*a; o.grass+=l.grass*a; o.crop+=l.crop*a; } return o; };
    Sum was; std::printf("years  crust lichen  moss  grass  crops, hectares\n");
    for (const double t:{0.,1.,3.,5.,10.,20.,40.,80.,150.,200.}) { const Sum o=sum(t); std::printf("%5.0f %6.2f %6.2f %5.2f %6.2f %6.2f\n",t,o.crust,o.lichen,o.moss,o.grass,o.crop);
        if (t==0) need(o.crust+o.lichen+o.moss+o.grass+o.crop==0,"nothing lives there on the day of the landing",o.crust);
        if (t==3) need(o.crop>0 && o.crop>o.grass*3,"the crops are first",o.crop);
        if (t==10) need(o.lichen<o.crust*.3,"lichens follow the crust",o.lichen/o.crust);
        need(o.crust>=was.crust*.97 && o.lichen>=was.lichen*.97 && o.moss>=was.moss*.9 && o.grass>=was.grass*.97 && o.crop>=was.crop,"nothing goes back",t); was=o; }
    // The front of the grass: how far along the river it has come, against 8 m a year on land and three times that by the water.
    const auto front=[&](double t) { g->years(t); double far=0; for (double x=0;x<1200;x+=2) { double most=0; for (double y=100;y<150;y+=5) most=std::max(most,g->at(x,y,.03,2).grass); if (most>.25) far=x; } return far; };
    const double a=front(20), b=front(40); need(b>a+150 && b<a+800,"metres of river bank won in twenty years",b-a);
    // Far from water the desert stays a desert.
    g->years(200); double dry=0; for (double x=-900;x<900;x+=7) dry=std::max(dry,g->at(x,-300,.03,5).grass); need(dry<.05,"grass away from the river after two hundred years",dry);
    double under=0; for (int k=0;k<g->fields(200);++k) { const auto p=g->field(k); under=std::max(under,p[1]); } need(under<150-12,"the fields end before the bank",under);
    // Tiles tell the same as places, blades follow the cover, and the ground is not lifted.
    const Vec at=g->place(40,130); double p, q; const int face=faceOf(at,p,q), level=17; const double k=std::ldexp(1.,level); const Tile tile{face,level,int((p+1)/2*k),int((q+1)/2*k)}; std::vector<double> h(35*35), h0(35*35); std::vector<Cover> c(35*35), c0(35*35);
    g->years(80); s->fill(tile,32,h.data(),c.data()); g->years(0); s->fill(tile,32,h0.data(),c0.data()); double green=0; bool same=true; for (int i=0;i<35*35;++i) { green+=c[std::size_t(i)].grass/255./(35*35); same&=h[std::size_t(i)]==h0[std::size_t(i)]; } need(green>.2,"share of grass on a tile by the river",green); need(same && c0[600].grass==0,"the ground keeps its form",same);
    // Plants stand among the stones and do not dye them; close up they are patches, and those cover as much of the ground as the share seen from afar.
    double tint=0, plants=0; g->years(80); s->fill(tile,32,h.data(),c.data()); for (std::size_t i=0;i<c.size();++i) if (c[i].lake<128 && c[i].grass>60) { tint=std::max(tint,std::fabs(c[i].stone[0]-c0[i].color[0])+std::fabs(c[i].stone[1]-c0[i].color[1])+std::fabs(c[i].stone[2]-c0[i].color[2])); plants+=c[i].color[1]>c[i].color[0]; }
    need(plants>50,"places of the tile under green plants",plants); need(tint<1,"stones keep the colour they had before the life came",tint);
    const auto mean=[&](int deep, double& between) { const double z=std::ldexp(1.,deep); double all=0; int n=0; between=0; for (int k=0;k<60;++k) { const Vec q=g->place(-60+k*3.1,122); double a, b; const int f=faceOf(q,a,b); const Tile t{f,deep,int((a+1)/2*z),int((b+1)/2*z)}; g->years(30); s->fill(t,32,h.data(),c.data());
        const int col=std::clamp(int(((a+1)/2*z-t.x)*32+1.5),1,33), row=std::clamp(int(((b+1)/2*z-t.y)*32+1.5),1,33), wide=deep<18 ? 0 : 16;      // the place itself from afar, a square of two metres round it close up
            for (int j=std::max(row-wide,1);j<=std::min(row+wide,33);++j) for (int i=std::max(col-wide,1);i<=std::min(col+wide,33);++i) if (const auto& o=c[std::size_t(j*35+i)]; o.lake<128) { all+=o.grass/255.; between+=o.grass>25 && o.grass<230; ++n; } } between/=n; return all/n; };
    double soft=0, sharp=0; const double afar=mean(16,soft), close=mean(22,sharp); need(std::fabs(afar-close)<.12,"share of grass from afar and close up differ by",close-afar); need(sharp<.35,"share of the ground between bare and green, close up",sharp);
    if (count>1) edmunds(v[1]);
    if (count>2) { const int S=400; std::vector<unsigned char> px(std::size_t(S*4)*S*3); int n=0; for (const double t:{5.,20.,60.,150.}) { g->years(t); for (int j=0;j<S;++j) for (int i=0;i<S;++i) { const double x=(i-S/2)*2., y=(S/2-j)*2.; const Tile one{0,0,0,0}; (void)one; const auto l=g->at(x,y,.03,2); unsigned char* o=&px[std::size_t((j*S*4+n*S+i)*3)]; const double b=1-.6*l.crust-.2*l.moss; o[0]=(unsigned char)(200*b*(1-l.grass)*(1-l.crop)+60*l.lichen); o[1]=(unsigned char)(170*b*(1-.3*l.grass)+40*l.crop); o[2]=(unsigned char)(130*b*(1-l.grass)*(1-l.crop)); if (y>150 && y<210) { o[0]=40; o[1]=80; o[2]=150; } if (x*x+y*y<900) o[0]=255; } ++n; }
        std::ofstream f(v[2],std::ios::binary); f<<"P6 "<<S*4<<" "<<S<<" 255\n"; f.write(reinterpret_cast<const char*>(px.data()),std::streamsize(px.size())); }
    return bad ? 1 : 0;
}
