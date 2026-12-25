// The plants that a planet's numbers give (src/Herbarium.h): the same twice, unlike one another and unlike those of the next planet, stems that
// carry their own weight, storeys filled where it is warm and wet, and bodies that grow without a fault, on 200 planets drawn by lot.
//   flora_herbarium [NAME]      with a name (SamplesWorld.h): prints its list
#include "../examples/flora/SamplesWorld.h"
#include "../src/FloraGrow.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <set>
#include <thread>
using namespace aiverse::genesis; using namespace genesis::florist; namespace H=aiverse::genesis::herbarium; using namespace aiverse::genesis::flora;

namespace {
int bad=0; std::mutex door; void check(bool ok, const std::string& what) { if (ok) return;
    std::lock_guard<std::mutex> g(door); if (++bad<60) std::printf("FAIL %s\n",what.c_str()); }
const char* kStorey[]={"emergent","roof","middle","understorey","shrub","floor","shore","climber","guest"};
const char* kForm[]={"none","cap","column","pads","barrel","bladder","cup","tube","sail","coil","coral","bracket","lattice","cushion","puff"};
const char* kBlade[]={"lance","oval","heart","round","arrow","lobed","hand","strap","needle","scale","fan","spoon","star","ribbon","thread"};
const char* kCompound[]={"simple","pinnate","twice-pinnate","palmate","frond","trifoliate"};
const char* kOutline[]={"cone","column","dome","umbrella","vase","weeping","tiers"};
const char* kRoot[]={"plain","flare","buttress","stilts","props","knees","mound"};
const char* kBark[]={"fissured","plates","smooth","peeling","rings","scales","thorny","corky","plaited","fleshy","fibrous"};
const char* kFlower[]={"none","star","bell","disc","trumpet","globe","spike","plume","cone"};
std::string hex(V c) { char t[16]; std::snprintf(t,sizeof t,"#%02x%02x%02x",flora::detail::srgb(c.x),flora::detail::srgb(c.y),flora::detail::srgb(c.z)); return t; }

void print(const H::Input& in, const std::vector<H::Species>& all) {
    const auto lands=H::detail::lands(in.planet); for (std::size_t i=0;i<lands.size();++i) { const auto& l=lands[i]; std::printf("land %zu: %.1f C (%.0f..%.0f), %.0f mm, dryness %.2f, wind load %.2f, light %.2f, trees %.0f m, cover %.2f, %.1f %% of the globe\n",i,l.T,l.cold,l.hot,l.rain,l.arid,l.wind,l.light,l.roofM,l.cover,l.area*100); }
    int n=0; for (const auto& s:all) { const auto& g=s.genome; double near=1; for (const auto& o:all) if (&o!=&s) near=std::min(near,H::distance(o.genome,g)); std::printf("%2d %-11s %-14s land %d kin %d %6.2f x %5.2f m, share %.2f, %3.0f..%2.0f C, %4.0f..%5.0f mm, open %2d, nearest %.2f\n   ",n++,kStorey[int(s.storey)],s.name.c_str(),s.land,s.kin,s.tallM,s.wideM,s.share,s.warmFrom,s.warmTo,s.rainFrom,s.rainTo,s.open,near);
        if (g.wood.present) { const auto& w=g.wood; std::printf("wood %d trunk(s) fused %.2f r %.3f coil %.1f swell %.1f fork %d orders %d %s root %s lianas %.1f guests %.1f beard %.1f | ",w.trunks,w.fused,w.radius,w.coil,w.swell,w.fork,w.orders,kOutline[int(w.outline)],kRoot[int(w.root)],w.lianas,w.guests,w.beard); if (g.leaf.present) std::printf("leaf %s %s%s %.2f m w %.2f holes %.1f pattern %d %s | ",kBlade[int(g.leaf.blade)],kCompound[int(g.leaf.compound)],g.leaf.tuft ? " tuft" : "",g.leaf.length,g.leaf.width,g.leaf.holes,int(g.leaf.pattern),hex(g.leaf.top).c_str()); else std::printf("no leaves | "); std::printf("rind %s %s",kBark[int(g.rind.kind)],hex(g.rind.base).c_str()); }
        else { const auto& f=g.flesh; std::printf("flesh %s x%d w %.2f ribs %d joints %d branch %.1f spines %.1f glow %.1f %s inside %s",kForm[int(f.form)],f.count,f.wide,f.ribs,f.joints,f.branch,f.spines,f.glow,hex(f.skin).c_str(),hex(f.inside).c_str()); }
        std::printf(" | %s %s\n   %s\n",kFlower[int(g.bloom.flower)],hex(g.bloom.petal).c_str(),s.line.c_str()); }
}
/// All numbers of a genome that a reader could tell apart, as text.
std::string text(const std::vector<H::Species>& all) { std::string t; char b[400]; for (const auto& s:all) { const auto& g=s.genome; std::snprintf(b,sizeof b,"%s|%s|%llu|%.12g %.12g %.12g %d %.12g|%.12g %.12g %d %d|%.12g %.12g %d|%.12g %.12g %.12g\n",s.name.c_str(),s.line.c_str(),(unsigned long long)g.seed,s.share,s.tallM,s.wideM,int(s.storey),s.rainFrom,g.wood.radius,g.wood.coil,g.wood.trunks,int(g.wood.root),g.leaf.length,g.leaf.top.y,int(g.leaf.blade),g.flesh.wide,g.flesh.skin.x,g.rind.base.x); t+=b; } return t; }

/// The crown of a tree as it stands: its width against its height, how far its weight is from over its foot (shares of its radius), and how many
/// layers of leaf lie over a point of the ground under it, as foresters count it.
struct Crown { double ratio=0, off=0, cover=0; };
Crown crown(const Model& m, int level) {
    Crown c; const auto& v=m.variants[0]; const auto& leaf=v.level[level].leaf; const auto& im=m.leaves.colour; double all=0, x=0, z=0; std::vector<std::pair<double,double>> far; for (std::size_t i=0;i+2<leaf.index.size();i+=level ? 3 : 15) { const auto &a=leaf.vertices[leaf.index[i]], &b=leaf.vertices[leaf.index[i+1]], &d=leaf.vertices[leaf.index[i+2]]; const double area=.5*creature::len(creature::cross(b.p-a.p,d.p-a.p)); double full=0; for (int k=0;k<10;++k) { const double q=(k%4+.5)/4, w=(k*.618-std::floor(k*.618))*(1-q), u=a.u*(1-q-w)+b.u*q+d.u*w, t=a.v*(1-q-w)+b.v*q+d.v*w; full+=im.at(std::clamp(int(u*im.w),0,im.w-1),std::clamp(int(t*im.h),0,im.h-1))[3]>127 ? .1 : 0; } const V p=(a.p+b.p+d.p)*(1/3.); const double s=area*full; all+=s; x+=p.x*s; z+=p.z*s; far.push_back({std::hypot(p.x,p.z),s}); }
    if (all<=0) return c; std::sort(far.begin(),far.end()); double sum=0, r=0; for (const auto& f:far) { sum+=f.second; r=f.first; if (sum>.97*all) break; } c.ratio=2*r/v.height; c.off=std::hypot(x,z)/all/r; c.cover=all/(kPi*r*r); if (!level) c.cover*=5; return c;
}
void whole(const std::string& who, const Model& m) {
    check(m.variants.size()==1 && m.leaves.colour.w>0 && m.rind.colour.w>0,who+": nothing grew");
    for (const auto& v:m.variants) { check(v.height>0 && std::isfinite(v.height) && std::isfinite(v.crown),who+": no size");
        for (int l=0;l<kLevels;++l) { std::size_t faces=0; for (const Mesh* x:{&v.level[l].rind,&v.level[l].leaf}) { faces+=x->index.size()/3; bool finite=true, unit=true, inside=true; for (const auto& q:x->vertices) { finite&=std::isfinite(q.p.x+q.p.y+q.p.z+q.u+q.v+q.open+q.sway+q.phase); const double n=creature::len(q.n); unit&=std::fabs(n-1)<.02; } for (auto i:x->index) inside&=i<x->vertices.size(); check(finite,who+": a vertex is not a number"); check(unit,who+": a normal is not of unit length"); check(inside && x->index.size()%3==0,who+": a triangle without corners"); } check(faces>0,who+": empty at level "+std::to_string(l)); check(int(faces)<=kMost[l],who+": "+std::to_string(faces)+" triangles at level "+std::to_string(l)); } }
}

void list(const std::string& who, const H::Input& in, const std::vector<H::Species>& all, double& least) {
    const double G=double(in.planet.env.gravity_mg)/1000; std::set<std::string> names; for (const auto& s:all) { names.insert(s.name); const auto& g=s.genome; const std::string me=who+": "+s.name;
        check(!s.name.empty() && !s.line.empty(),me+": no name or no reason"); check(s.tallM>=.015 && s.tallM<=90 && s.wideM>0 && s.wideM<80,me+": size"); check(s.share>0 && s.share<=1 && s.warmFrom<s.warmTo && s.rainFrom<s.rainTo,me+": where it lives");
        // A stem does not buckle under its own weight, by Greenhill; stems that lean on others are free of it.
        const double own=g.wood.radius*(g.wood.trunks>1 && g.wood.fused<.3 ? std::min(1.,1.2/std::sqrt(double(g.wood.trunks))) : 1);
        if (g.wood.present && s.storey!=H::Storey::climber && g.wood.height>.5) check(g.wood.height*1.4<=std::cbrt(1.96*1.1e10*own*own/(900*9.80665*G)),me+": would buckle");
        if (g.wood.present) check(g.wood.radius<g.wood.height*.3,me+": thicker than high");
        if (g.leaf.present) { const V c=g.leaf.top; check(c.y>=.9*std::min(c.x,c.z),me+": a purple leaf"); check(c.z<=1.4*c.y,me+": a blue leaf"); check(H::detail::lum(c)>=.02,me+": a leaf too dark to read"); if (g.leaf.compound==Compound::simple && g.leaf.length>.7 && g.leaf.width>.4 && s.storey!=H::Storey::shore) check(g.leaf.holes>0 || g.leaf.lobes>0 || g.leaf.wave>.3,me+": one great flat leaf"); }
        check(g.wood.present || g.flesh.form!=Form::none,me+": no body"); }
    check(names.size()==all.size(),who+": two species of one name");
    for (std::size_t i=0;i<all.size();++i) for (std::size_t j=0;j<i;++j) { const double q=H::distance(all[i].genome,all[j].genome); least=std::min(least,q); check(q>=.2,who+": "+all[i].name+" and "+all[j].name+" are alike"); check(std::fabs(q-H::distance(all[j].genome,all[i].genome))<1e-12,who+": distance is not the same both ways"); }
}
}

int main(int argc, char** argv) {
    if (argc>1) { H::Input in; if (!worldInput(argv[1],in)) return 2; print(in,H::make(in,argc>2 ? std::atoi(argv[2]) : 20)); return 0; }
    double least=1, nearest=1, sum=0; int pairs=0; std::vector<std::vector<H::Species>> of; std::vector<std::string> name;
    for (const auto& w:worldNumbers()) { H::Input in; worldInput(w.name,in); auto all=H::make(in); check(all.size()>=10,std::string(w.name)+": few plants"); check(text(all)==text(H::make(in)),std::string(w.name)+": another list the second time"); list(w.name,in,all,least); of.push_back(std::move(all)); name.push_back(w.name); }
    for (std::size_t i=0;i<of.size();++i) for (std::size_t j=0;j<i;++j) { const double q=H::distance(of[i],of[j]); nearest=std::min(nearest,q); sum+=q; ++pairs; check(q>=.22,name[i]+" and "+name[j]+": plants alike, "+std::to_string(q)); }
    std::printf("own planets: nearest species %.3f; lists apart %.3f at least, %.3f in the mean\n",least,nearest,sum/pairs);
    // The same numbers, another seed: strangers still.
    { H::Input in; worldInput("jungle-moon",in); double low=1; std::vector<std::vector<H::Species>> l; for (int i=0;i<12;++i) { in.seed=std::uint64_t(9000+i); l.push_back(H::make(in)); } for (std::size_t i=0;i<l.size();++i) for (std::size_t j=0;j<i;++j) low=std::min(low,H::distance(l[i],l[j])); std::printf("same numbers, other seed: %.3f at least\n",low); check(low>=.17,"another seed gives the same plants"); }
    // The jungle moon: all storeys, giants over the roof, the climate of Biome.h.
    { H::Input in; worldInput("jungle-moon",in); const auto& all=of[0]; std::set<H::Storey> z; int main=0; double roof=0, over=0; for (const auto& s:all) if (!s.land) { ++main; z.insert(s.storey); if (s.storey==H::Storey::roof) roof=std::max(roof,s.tallM); if (s.storey==H::Storey::emergent) over=std::max(over,s.tallM); } check(main>=8,"jungle-moon: few species of the jungle"); for (auto q:{H::Storey::emergent,H::Storey::roof,H::Storey::middle,H::Storey::understorey,H::Storey::floor,H::Storey::climber,H::Storey::guest}) check(z.count(q),std::string("jungle-moon: nobody in storey ")+kStorey[int(q)]); check(over>roof*1.1,"jungle-moon: no giants over the roof");
        // Known apart by their outline alone: no two trees of the main land of one kind; crowns as wide as in a rain forest of the Earth.
        std::set<int> kinds; int trees=0; for (const auto& s:all) if (!s.land && s.genome.wood.present && s.genome.wood.orders>0 && (s.storey==H::Storey::roof || s.storey==H::Storey::middle || s.storey==H::Storey::emergent)) { ++trees; kinds.insert(H::detail::silhouette(s.genome)); const double r=s.wideM/s.tallM; check(s.storey==H::Storey::emergent ? r>.45 && r<.85 && s.wideM>25 && s.genome.wood.radius>.8 : s.storey==H::Storey::roof ? r>.45 && r<1.45 : r>.3,"jungle-moon: "+s.name+", crown "+std::to_string(r)+" of the height"); } check(trees>=3 && int(kinds.size())==trees,"jungle-moon: two trees of one outline"); for (const auto& s:all) if (s.genome.leaf.present && !s.land) check(s.genome.leaf.sere<=1/140.,"jungle-moon: "+s.name+" is dying"); 
        const auto at=biome::atlas(in.planet); double area=0, T=0, rain=0; for (const auto& b:at.biomes) if (b.kind==biome::Kind::rainforest) { area+=double(b.areaPpm); T+=double(b.meanMilliC)/1000*double(b.areaPpm); rain+=double(b.rainYearMm)*double(b.areaPpm); } const auto l=H::detail::lands(in.planet)[0]; check(area>0 && std::fabs(l.T-T/area)<4 && std::fabs(l.rain/(rain/area)-1)<.25,"jungle-moon: another climate than that of Biome.h"); }
    // Heavier worlds bear lower trees with thicker stems.
    { H::Input in; worldInput("jungle-moon",in); double last=1e9, slim=1e9; for (int g:{350,700,1400,2800}) { in.planet.env.gravity_mg=g; double h=0, ratio=0; int n=0; for (const auto& s:H::make(in)) if (!s.land && s.storey==H::Storey::roof && s.genome.wood.present) { h+=s.tallM; ratio+=s.genome.wood.height/s.genome.wood.radius; ++n; } h/=std::max(n,1); ratio/=std::max(n,1); check(n>0 && h<last,"trees do not grow lower as gravity rises"); check(ratio<slim*1.15,"stems do not thicken as gravity rises"); last=h; slim=ratio; } }
    // 200 planets by lot; the plants of the first 130 are grown.
    const auto t0=std::chrono::steady_clock::now(); creature::Dice d(20261224); int species=0, living=0, wetWarm=0; double made=0, growing=0; int storeys[H::kStoreys]{}, forms[15]{}; double low=1; struct Grown { std::string who; Genome genome; H::Storey storey; double tall, wide; }; std::vector<Grown> grown;
    for (int i=0;i<200;++i) { H::Input in; auto& P=in.planet; auto& e=P.env; e.gravity_mg=biome::I(1000*std::exp(d.in(std::log(.2),std::log(3.)))); e.pressure_Pa=biome::I(1e5*std::exp(d.in(-1.4,1.8))); e.oxygen_permille=100+d.pick(270); e.temperature_C=-12+d.pick(50); e.light_permille=500+d.pick(800); in.starK=d.in(2800,7300); e.red_permille=biome::I(1000*pigment::detail::redShare(in.starK)); e.ocean_permille=20+d.pick(930); e.rain_mm=biome::I(60*std::exp(d.in(0,4.2))); e.carbon_ppm=200+d.pick(5000); e.locked=in.starK<3900 && d.luck(.6); P.tiltTenths=d.pick(450); P.dayHours=8+d.pick(60); P.orbitMilliAU=200+d.pick(1800); P.eccentricityPermille=d.pick(120); in.airKg=1.2*double(e.pressure_Pa)/101325*288/(273+double(e.temperature_C)); in.seed=d.next(); in.soil={d.in(.1,.3),d.in(.07,.2),d.in(.05,.15)};
        const std::string who="planet "+std::to_string(i); const auto t1=std::chrono::steady_clock::now(); const auto all=H::make(in); made+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t1).count(); list(who,in,all,low); species+=int(all.size()); living+=!all.empty(); const auto lands=H::detail::lands(P); check(all.empty()==lands.empty(),who+": bare although something could grow"); if (!lands.empty() && lands[0].dry==0 && lands[0].zone==2 && lands[0].roofM>10) { ++wetWarm; int n=0; std::set<H::Storey> z; for (const auto& s:all) if (!s.land) { ++n; z.insert(s.storey); } check(n>=8,who+": warm and wet, but "+std::to_string(n)+" species"); check(z.size()>=5,who+": storeys are missing"); }
        for (const auto& s:all) { if (i>=130) { ++storeys[int(s.storey)]; ++forms[int(s.genome.flesh.form)]; continue; } ++storeys[int(s.storey)]; ++forms[int(s.genome.flesh.form)]; grown.push_back({who+": "+s.name,s.genome,s.storey,s.tallM,s.wideM}); } }
    double thin=99, lop=0, slim2=9, broad=0; int trees=0, leaning=0; double cover=0;
    // Every one of them grows; two hands, for this is nearly all of the work.
    const auto t2=std::chrono::steady_clock::now(); { std::atomic<std::size_t> next{0}; const auto hand=[&] { for (std::size_t i;(i=next++)<grown.size();) { const auto& s=grown[i]; const Model m=grow(s.genome,128,1); whole(s.who,m); const auto shape=flora::detail::crownOf(s.genome,s.genome.wood.height); if (!shape.broad || !s.genome.leaf.present || s.genome.wood.height<5) continue;
            // A broad crown is as wide as its numbers say, closed, and stands over its foot, but for what the lean of the trunk moves it.
            const Crown c=crown(m,0), far=crown(m,2); const double lean=std::fabs(s.genome.wood.lean)*s.genome.wood.height/shape.reach; const std::string t=s.who+": "; const double says=2*shape.reach/s.genome.wood.height; check(std::fabs(c.ratio-says)<.3*says+1.4*flora::detail::sprigSize(s.genome,s.genome.wood.height)/s.genome.wood.height+2*std::fabs(s.genome.wood.lean)+.05,t+"crown "+std::to_string(c.ratio)+" of its height, not "+std::to_string(says)); check(c.cover>.9,t+"nearly bare, "+std::to_string(c.cover)+" layers of leaf"); check(far.cover>std::min(1.,.25*c.cover),t+"bare from afar, "+std::to_string(far.cover)+" of "+std::to_string(c.cover)); check(c.off<.32+lean,t+"lopsided, "+std::to_string(c.off)); std::lock_guard<std::mutex> g(door); ++trees; thin=std::min(thin,c.cover); cover+=c.cover; lop=std::max(lop,c.off-lean); leaning+=c.off>.25; if (s.storey==H::Storey::roof) { slim2=std::min(slim2,c.ratio); broad=std::max(broad,c.ratio); } } }; std::thread other(hand); hand(); other.join(); } growing=std::chrono::duration<double>(std::chrono::steady_clock::now()-t2).count();
    std::printf("200 planets, %d with plants, %d warm and wet, %d species, nearest two %.3f; lists %.1f ms each, bodies %.1f ms each, %.0f s in all\nstoreys",living,wetWarm,species,low,made*5,growing*1000/double(std::max<std::size_t>(grown.size(),1)),std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()); for (int i=0;i<H::kStoreys;++i) std::printf(" %s %d",kStorey[i],storeys[i]); std::printf("\n%d broad crowns: %.1f layers of leaf in the mean, %.1f at least; %.2f off the foot at most; roof trees %.2f to %.2f as wide as high",trees,cover/std::max(trees,1),thin,lop,slim2,broad); std::printf("\nforms"); for (int i=0;i<15;++i) std::printf(" %s %d",kForm[i],forms[i]); std::printf("\n%d faults\n",bad); return bad!=0;
}
