// genesis_globe: a planet's globe from the model's numbers, for the viewer examples/atlas/orbit.js.
//   genesis_globe '{"planet":"toi-700d"}' OUT [--seed N] [--width 2048] [--relief examples/planets/earth-relief.bin] [--color examples/planets/mars-color.jpg] [--cover examples/planets/earth-cover.jpg]
//
// Writes to OUT:
//   globe.json    the numbers the viewer draws with: radius, sea, air, star, colours, plants, caption
//   height.bin    relief, width x width/2 int16 (metres / 2 above sea level, metres / 8 below), each row
//                 as differences, low and high bytes apart, zlib
//   life.jpg      red trees, green grass, blue ice;   ground.jpg  red loose sand, green warm month, blue tone
//   clouds.jpg    red thick cloud, green cirrus: a flat picture of the sky
//   cloud-layer.jpg  the same sky for clouds with a body, only on planets with separate clouds: red amount (the edge of a
//                 cloud at a fifth), green cirrus, blue how high the clouds of the place reach in the layer `clouds` of globe.json
// genesis_globe --numbers FILE: for every line of FILE, a planet request with "id", prints that id and the planet as numbers without maps:
// the page makes the maps itself (examples/planet/Imagine.h). Planets without a surface are left out.
//
// `--relief`: measured heights, a height.bin or a 16-bit big-endian PGM (32768 = sea level, metres); else
// the relief is drawn from the seed. `--drawn`: such heights drawn before, those of the same planet at another
// age: laid on like measured ones, and the planet stays one of the seed (`make`, by which its animals are made).
// `--photo`: the land as it looks from above, black where unknown; goes along as photo.jpg for the viewer on AIVERSE.
// `--cover`: what covers the land, an equirectangular JPEG: red trees, green herbs, blue ice, each a share of the ground.
// `--color`: the measured colour of the ground, an equirectangular JPEG of square roots of the reflectance;
// it goes to OUT/color.jpg and its white places are the ice.
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "third_party/stb_image_write/stb_image_write.h"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_JPEG
#define STBI_SUPPORT_ZLIB
#include "third_party/stb/stb_image.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
#include "Exoplanet.h"
#include "Foliage.h"
#include "GlobeFiles.h"
#include "Mineral.h"
#include "Sky.h"
#include "Surface.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace aiverse;
using plugins::json::Value;
namespace g=aiverse::genesis;

namespace {
Value call(const std::string& method,const std::string& request) {
    plugins::Result result;
    plugins::call("genesis",method,request,[&](const plugins::Result& r) { result=r; });
    plugins::pump();
    if (!result.ok) throw std::runtime_error(method+": "+result.error);
    return plugins::json::parseOr(result.data);
}
double num(const Value& v,const char* key,double def) {
    const auto* f=v.find(key);
    if (!f) return def;
    if (f->isObject()) return (*f)["value"].num(def);
    return f->type==Value::Type::Bool ? (f->b ? 1 : 0) : f->num(def);
}
std::string text(const Value& v,const char* key) { const auto* f=v.find(key); return f && f->type==Value::Type::String ? f->s : std::string(); }
std::string fix(double v,int digits=4) { char b[64]; std::snprintf(b,sizeof b,"%.*g",digits,v); return b; }
template<class A> std::string rgb(const A& c,double scale) { return "["+fix(double(c[0])*scale)+","+fix(double(c[1])*scale)+","+fix(double(c[2])*scale)+"]"; }
std::string quote(const std::string& s) { return plugins::json::dump(Value::string(s)); }
void save(const std::filesystem::path& p,const std::string& data) {
    std::ofstream f(p,std::ios::binary); f.write(data.data(),std::streamsize(data.size()));
    if (!f) throw std::runtime_error("cannot write "+p.string());
}
void jpeg(const std::filesystem::path& p,const std::vector<unsigned char>& px,int w,int h,int quality) {
    std::string out;
    stbi_write_jpg_to_func([](void* c,void* d,int n) { static_cast<std::string*>(c)->append(static_cast<char*>(d),std::size_t(n)); },&out,w,h,3,px.data(),quality);
    save(p,out);
}
std::vector<float> readRelief(const std::string& path,int w) {
    std::ifstream f(path,std::ios::binary);
    if (f.peek()!='P') {                                       // the same coding as height.bin
        const std::string z{std::istreambuf_iterator<char>(f),{}};
        const auto n=std::size_t(w)*std::size_t(w/2);
        std::vector<char> raw(n*2);
        if (stbi_zlib_decode_buffer(raw.data(),int(raw.size()),z.data(),int(z.size()))!=int(raw.size())) throw std::runtime_error("relief: not a height.bin of width "+std::to_string(w)+": "+path);
        std::vector<float> h(n);
        std::uint16_t last=0;
        for (std::size_t i=0;i<n;++i) {
            if (i%std::size_t(w)==0) last=0;
            const auto zig=unsigned((unsigned char)(raw[i]))|unsigned((unsigned char)(raw[n+i]))<<8;
            last=std::uint16_t(last+std::uint16_t((zig>>1)^(0u-(zig&1u))));
            const int v=std::int16_t(last);
            h[i]=float(v>0 ? v*2 : v*8);
        }
        return h;
    }
    std::string magic; int iw=0, ih=0, top=0;
    f>>magic>>iw>>ih>>top; f.get();
    if (magic!="P5" || iw!=w || ih!=w/2 || top!=65535) throw std::runtime_error("relief: expected a 16-bit PGM of "+std::to_string(w)+" x "+std::to_string(w/2));
    std::vector<unsigned char> raw(std::size_t(iw)*std::size_t(ih)*2);
    f.read(reinterpret_cast<char*>(raw.data()),std::streamsize(raw.size()));
    if (!f) throw std::runtime_error("relief: short file");
    std::vector<float> h(raw.size()/2);
    for (std::size_t i=0;i<h.size();++i) h[i]=float(raw[2*i]*256+raw[2*i+1])-32768.f;
    return h;
}
std::string heights(std::vector<std::uint8_t> raw) {
    int size=0;
    unsigned char* z=stbi_zlib_compress(raw.data(),int(raw.size()),&size,64);
    std::string out(reinterpret_cast<char*>(z),std::size_t(size));
    std::free(z);
    return out;
}
std::uint64_t seedOf(const std::string& id) { std::uint64_t s=1; for (const char c:id) s=s*1099511628211ull^std::uint64_t((unsigned char)c); return s; }
/// A planet as the model sees it: the generator's input and the entries of globe.json that no map decides, the last brace left open.
struct Described { g::globe::Input in; std::string fixed, name; };
Described describe(const std::string& asked,std::uint64_t seed) {
    Value request;
    if (!plugins::json::parse(asked,request) || !request.isObject()) throw std::runtime_error("expected a JSON object");
    const auto* nested=request.find("exoplanet");
    const Value astro=nested ? *nested : request;
    const Value exo=call("exoplanet",plugins::json::dump(astro));
    // radiusKm, gravityG: the true ones of a body smaller than the model takes, so that its relief is made for its own size.
    // What somebody who makes a planet up may pose beside the model: {"globe":{"rise","cratering","volcanoes","soil","rock","sand"}}.
    Value posed=Value::object(), ask=Value::object();
    for (const auto& [k,x]:request.obj) if (k=="globe") posed=x; else if (k!="radiusKm" && k!="gravityG") ask.set(k,x);
    ask.set("atlas",Value::number(std::int64_t(0)));
    const Value world=call("world",plugins::json::dump(ask));
    const Value& D=exo["derived"]; const Value& sum=world["exoplanet"]; const Value& P=world["planet"];

    // The planet as Biome.h and Surface.h see it.
    g::globe::Input in; in.seed=seed;
    auto& e=in.planet.env;
    e.gravity_mg=std::llround(num(P,"gravityMilliG",1000)); e.pressure_Pa=std::llround(num(sum,"pressurePa",101325));
    e.oxygen_permille=std::llround(num(P,"oxygenPermille",0)); e.temperature_C=std::llround(num(sum,"surfaceC",15));
    e.light_permille=std::llround(num(P,"lightPermille",1000)); e.red_permille=std::llround(num(P,"redPermille",500));
    e.ocean_permille=std::llround(num(P,"oceanPermille",0)); e.rain_mm=std::llround(num(P,"rainMm",0));
    e.carbon_ppm=std::llround(num(sum,"carbonDioxidePpm",0)); e.locked=num(D,"locked",0)>0;
    in.planet.tiltTenths=std::llround(num(D,"tiltDeg",0)*10); in.planet.dayHours=std::max<long long>(1,std::llround(num(D,"dayHours",24)));
    in.planet.orbitMilliAU=std::max<long long>(1,std::llround(num(D,"semiMajorAU",1)*1000)); in.planet.eccentricityPermille=std::llround(num(D,"eccentricity",0)*1000);
    g::surface::Planet sp;
    sp.env=e; sp.surface=text(sum,"surface"); sp.climate=text(sum,"climate"); sp.stage=text(sum,"stage");
    sp.liquidWater=num(sum,"liquidWater",0)>0; sp.cloudDeckPa=std::llround(num(sum,"cloudDeckPa",0));
    g::surface::read(sum,sp);
    auto look=g::surface::look(sp);
    if (look.sea==g::surface::Sea::water && look.life>=g::surface::Life::plants) {
        // Oxygen and water rust the iron on every grain: sand and dry soil of a living planet are ochre, not grey.
        const auto rust=[](auto& c,int r,int g,int b,int share) { c[0]+=(r-c[0])*share/100; c[1]+=(g-c[1])*share/100; c[2]+=(b-c[2])*share/100; };
        rust(look.minerals.sandR,450,330,165,85); rust(look.minerals.soilR,300,205,110,45);
    }
    in.rise=std::clamp(num(posed,"rise",1),0.0,4.0); in.cratering=std::clamp(num(posed,"cratering",1),0.0,4.0); in.volcanoes=std::clamp(num(posed,"volcanoes",1),0.0,6.0);
    if (look.ground!=g::surface::Ground::ice && look.ground!=g::surface::Ground::lava)      // colours of bare land, linear shares; ice and lava hide it
        for (auto [key,to]:{std::pair{"soil",&look.minerals.soilR},std::pair{"rock",&look.minerals.rockR},std::pair{"sand",&look.minerals.sandR}})
            if (const auto* c=posed.find(key); c && c->arr.size()==3) for (std::size_t k=0;k<3;++k) (*to)[k]=std::clamp<long long>(std::llround(c->arr[k].num(0)*1000),0,900);
    auto open=e; if (g::globe::frozenOver(in)) open.ocean_permille=1000;       // ice leaves no loose dust for the wind
    const auto air=g::sky::air(open,sp.cloudDeckPa);
    in.rocky=sp.surface!="envelope"; in.liquidWater=sp.liquidWater; in.overcast=look.overcast;
    in.plants=look.life>=g::surface::Life::plants; in.ageGyr=num(D,"ageGyr",4.57); in.waterOceans=num(D,"waterOceans",0);
    in.radiusKm=num(request,"radiusKm",num(D,"radiusEarth",1)*6371);
    e.gravity_mg=std::max<long long>(1,std::llround(num(request,"gravityG",double(e.gravity_mg)/1000)*1000));
    if (look.sea==g::surface::Sea::none) e.ocean_permille=0;
    Value canopy, herbs, kelp;
    for (const auto& p:world["plantPlans"].arr) {
        const auto layer=text(p,"layer"); const bool ok=num(p,"viable",0)>0;
        if (layer=="canopy" && ok) canopy=p; else if (layer=="shrub" && ok && !canopy.isObject()) canopy=p;
        else if (layer=="ground" && ok) herbs=p; else if (layer=="aquatic" && ok) kelp=p;
    }
    in.landPlants=herbs.isObject() || canopy.isObject();
    if (request.find("planet") && in.seed==1) in.seed=seedOf(text(request,"planet"));
    // The cloud cover the climate was solved with (Exoplanet.h).
    const double posedCover=num(astro,"cloudCover",-1);
    if (sp.liquidWater && !in.overcast) in.cloudCover=e.locked ? posedCover>=0 ? posedCover : g::exoplanet::detail::lockedCover(num(D,"fluxEarth",1)*1361) : (posedCover>=0 ? posedCover : g::exoplanet::detail::earthShortwave().cover)*std::sqrt(std::min(1.6,double(e.rain_mm)/892));
    const double starK=num(D,"starTemperatureK",5772), lum=num(D,"starLuminositySun",1), au=num(D,"semiMajorAU",1);
    // From the light that arrives and the temperature: the printed luminosity of a small star has one digit (Proxima 0.002).
    const double starRad=.00465*std::sqrt(std::max(num(D,"fluxEarth",lum/std::max(au*au,1e-8)),1e-9))*(5772/starK)*(5772/starK);
    auto plant=[&](const Value& p) {
        if (!p.isObject()) return std::string("null");
        // Leaves in the colour the conditions make (Foliage.h); a stem that is green itself goes with them.
        namespace pp=g::plantplan; const auto layer=text(p,"layer"), form=text(p,"leaf"), stem=text(p,"stem"); auto L=pp::Layer::canopy; for (const auto l:{pp::Layer::shrub,pp::Layer::ground,pp::Layer::aquatic}) if (pp::name(l)==layer) L=l;
        auto F=pp::Leaf::broad; for (int i=0;i<=int(pp::Leaf::pitcher);++i) if (pp::name(pp::Leaf(i))==form) F=pp::Leaf(i);
        const auto leaf=g::foliage::leaf(e,L,F,astro.find("photosynthesisEdgeNm")!=nullptr).color; const auto& S=p["stemColor"].arr; const double own=stem=="succulent" ? 1 : stem=="herbaceous" ? .9 : stem=="flexible" ? .8 : 0;
        const auto col=[](double r,double g,double b) { return "["+fix(r)+","+fix(g)+","+fix(b)+"]"; };
        return "{\"habit\":"+quote(text(p,"habit"))+",\"leaf\":"+quote(text(p,"leaf"))+",\"stem\":"+quote(text(p,"stem"))+",\"heightM\":"+fix(num(p,"heightMm",1000)/1000)+
            ",\"crownM\":"+fix(num(p,"crownMm",500)/1000)+",\"cover\":"+fix(num(p,"coverPermille",0)/1000)+",\"leafColor\":"+col(leaf[0],leaf[1],leaf[2])+",\"stemColor\":"+(own>0 || S.size()!=3 ? col(leaf[0]*own,leaf[1]*own,leaf[2]*own) : col(S[0].num(0),S[1].num(0),S[2].num(0)))+"}";
    };
    // The colour of a plain broad leaf in this light, for every plant that is made elsewhere: herbarium, giants, floating leaves.
    std::string pigment; if (canopy.isObject() || herbs.isObject()) { const auto c=g::foliage::leaf(e,g::plantplan::Layer::canopy,g::plantplan::Leaf::broad,astro.find("photosynthesisEdgeNm")!=nullptr).color; pigment=",\"leafColor\":["+fix(c[0])+","+fix(c[1])+","+fix(c[2])+"]"; }
    const std::string fixed="{\"schema\":1,\"name\":"+quote(text(sum,"name"))+",\"seed\":"+std::to_string(in.seed)+
        ",\"radiusKm\":"+fix(in.radiusKm,6)+",\"gravityG\":"+fix(double(e.gravity_mg)/1000)+",\"dayHours\":"+fix(double(in.planet.dayHours),6)+",\"tiltDeg\":"+fix(num(D,"tiltDeg",0))+
        ",\"locked\":"+(e.locked ? "true" : "false")+",\"rocky\":"+(in.rocky ? "true" : "false")+
        ",\"stage\":"+quote(sp.stage)+",\"climate\":"+quote(sp.climate)+",\"surfaceC\":"+fix(num(sum,"surfaceC",15))+",\"pressurePa\":"+fix(double(e.pressure_Pa),6)+
        ",\"sea\":"+quote(g::surface::name(look.sea))+",\"overcast\":"+(look.overcast ? "true" : "false")+",\"rainMm\":"+std::to_string(e.rain_mm)+
        ",\"ground\":{\"kind\":"+quote(g::surface::name(look.ground))+",\"soil\":"+rgb(look.minerals.soilR,.001)+",\"rock\":"+rgb(look.minerals.rockR,.001)+",\"sand\":"+rgb(look.minerals.sandR,.001)+"}"+
        (look.ground==g::surface::Ground::lava || in.volcanoes>=2.5 ? ",\"volcanic\":true" : "")+",\"plants\":{\"canopy\":"+plant(canopy)+",\"ground\":"+plant(herbs)+",\"aquatic\":"+plant(kelp)+pigment+"}"+
        ",\"star\":{\"temperatureK\":"+fix(starK,5)+",\"color\":"+rgb(air.star,.001)+",\"radiusRad\":"+fix(starRad)+",\"fluxEarth\":"+fix(num(D,"fluxEarth",1))+"}"+
        ",\"air\":"+g::sky::json(air);
    return {in,fixed,text(sum,"name")};
}
/// The planets of a list without maps, one `"id":{...}` a line.
int numbers(const char* list) {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    std::ifstream f(list); int bad=0;
    for (std::string line;std::getline(f,line);) try {
        Value v; if (!plugins::json::parse(line,v) || !v.isObject()) throw std::runtime_error("expected a JSON object a line");
        const auto id=text(v,"id"); Value ask=Value::object();
        for (const auto& [k,x]:v.obj) if (k!="id") ask.set(k,x);
        const auto d=describe(plugins::json::dump(ask),ask.find("planet") ? 1 : seedOf(id));       // a planet of the atlas keeps its seed
        if (d.in.rocky) std::cout<<quote(id)<<":"<<d.fixed<<",\"relief\":\"drawn\",\"color\":\"model\",\"cover\":\"model\",\"photo\":false,\"make\":"<<g::globe::recipe(d.in)<<"}\n";
    } catch (const std::exception& x) { ++bad; std::cerr<<x.what()<<": "<<line<<"\n"; }
    return bad ? 1 : 0;
}
} // namespace

int main(int argc,char** argv) try {
    if (argc==3 && std::string(argv[1])=="--numbers") return numbers(argv[2]);
    if (argc<3) { std::cerr<<"usage: genesis_globe '<planet request>' OUT [--seed N] [--width 2048] [--relief height.bin|file.pgm | --drawn height.bin] [--color file.jpg] [--cover file.jpg] [--photo file.jpg]\n       genesis_globe --numbers FILE\n"; return 2; }
    std::uint64_t seed=1; int width=0;
    std::string relief, color, cover, photo; bool drawn=true;
    for (int i=3;i+1<argc;i+=2) {
        const std::string k=argv[i];
        if (k=="--seed") seed=std::stoull(argv[i+1]);
        else if (k=="--width") width=std::clamp(std::stoi(argv[i+1])/4*4,64,8192);
        else if (k=="--relief" || k=="--drawn") { relief=argv[i+1]; drawn=k=="--drawn"; }
        else if (k=="--color") color=argv[i+1];
        else if (k=="--cover") cover=argv[i+1];
        else if (k=="--photo") photo=argv[i+1];
        else throw std::runtime_error("unknown option "+k);
    }
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    auto [in,fixed,name]=describe(argv[1],seed);
    if (width) in.width=width;
    if (!relief.empty()) in.relief=readRelief(relief,in.width);

    auto m=g::globe::make(in);
    const std::filesystem::path out=argv[2];
    std::filesystem::create_directories(out);
    if (!color.empty()) {
        std::ifstream f(color,std::ios::binary);
        const std::string jpg{std::istreambuf_iterator<char>(f),{}};
        int cw=0, ch=0, n=0;
        unsigned char* px=stbi_load_from_memory(reinterpret_cast<const unsigned char*>(jpg.data()),int(jpg.size()),&cw,&ch,&n,3);
        if (!px || cw!=2*ch) throw std::runtime_error("color: expected an equirectangular JPEG: "+color);
        double white=0, all=0;
        for (int y=0;y<m.h;++y) {
            const double area=std::sin((y+.5)/m.h*3.14159265358979);
            for (int x=0;x<m.w;++x) {
                const auto at=(std::size_t(std::int64_t(2*y+1)*ch/(2*m.h))*std::size_t(cw)+std::size_t(std::int64_t(2*x+1)*cw/(2*m.w)))*3;
                const double t=std::clamp((px[at+2]/255.0-.42)/.24,0.0,1.0);         // dust is dark in blue, frost is not
                const float ice=float(t*t*(3-2*t));
                if (cover.empty()) m.ice[std::size_t(y)*std::size_t(m.w)+std::size_t(x)]=ice;
                white+=area*(ice>.5f); all+=area;
            }
        }
        std::free(px);
        m.iceShare=white/all;
        save(out/"color.jpg",jpg);
    }
    if (!cover.empty()) {                                      // what grows and lies on the land as satellites saw it
        std::ifstream f(cover,std::ios::binary);
        const std::string jpg{std::istreambuf_iterator<char>(f),{}};
        int cw=0, ch=0, n=0;
        unsigned char* px=stbi_load_from_memory(reinterpret_cast<const unsigned char*>(jpg.data()),int(jpg.size()),&cw,&ch,&n,3);
        if (!px || cw!=2*ch) throw std::runtime_error("cover: expected an equirectangular picture: "+cover);
        double white=0, all=0;
        for (int y=0;y<m.h;++y) {
            const double area=std::sin((y+.5)/m.h*3.14159265358979);
            for (int x=0;x<m.w;++x) {
                const auto i=std::size_t(y)*std::size_t(m.w)+std::size_t(x), at=(std::size_t(std::int64_t(2*y+1)*ch/(2*m.h))*std::size_t(cw)+std::size_t(std::int64_t(2*x+1)*cw/(2*m.w)))*3;
                if (m.height[i]>0) { m.trees[i]=px[at]/255.f; m.grass[i]=px[at+1]/255.f; m.ice[i]=px[at+2]/255.f; }
                white+=area*(m.ice[i]>.5f); all+=area;
            }
        }
        std::free(px);
        m.iceShare=white/all;
    }
    const auto files=g::globe::packed(m,!relief.empty() && !m.plates && in.rocky);
    save(out/"height.bin",heights(files.relief));
    const int w=m.w/2, h=m.h/2;
    std::vector<unsigned char> c(m.cloud.size()*3);
    for (std::size_t i=0;i<m.cloud.size();++i) { c[3*i]=g::globe::share(m.cloud[i]); c[3*i+1]=g::globe::share(m.cirrus[i]); c[3*i+2]=0; }
    if (!photo.empty()) std::filesystem::copy_file(photo,out/"photo.jpg",std::filesystem::copy_options::overwrite_existing);
    jpeg(out/"life.jpg",files.life,w,h,95); jpeg(out/"ground.jpg",files.ground,w,h,95);      // up to 90 the colours are packed by fours: trees that end at a coast became ice there
    jpeg(out/"clouds.jpg",c,m.w,m.h,84);
    if (!files.clouds.empty()) jpeg(out/"cloud-layer.jpg",files.clouds,m.w,m.h,91);

    const auto word=[](bool measured,const char* other) { return measured ? "\"measured\"" : other; };
    const std::string j=fixed+",\"relief\":"+word(!drawn,"\"drawn\"")+",\"color\":"+word(!color.empty(),"\"model\"")+",\"cover\":"+word(!cover.empty(),"\"model\"")+",\"photo\":"+(photo.empty() ? "false" : "true")+(in.rocky && drawn ? ",\"make\":"+g::globe::recipe(in) : std::string())+","+files.globe+"}\n";      // make: the numbers its animals come from (src/Bestiary.h)
    save(out/"globe.json",j);
    std::cout<<name<<": sea "<<fix(m.oceanShare*100,3)<<" %, ice "<<fix(m.iceShare*100,3)<<" %, cloud "<<fix(m.cloudShare*100,3)<<" %, trees "<<fix(m.treeShare*100,3)
             <<" %, heights "<<fix(m.low)<<".."<<fix(m.high)<<" m, craters "<<m.craters<<"\n";
    return 0;
} catch (const std::exception& x) { std::cerr<<"genesis_globe: "<<x.what()<<"\n"; return 1; }
