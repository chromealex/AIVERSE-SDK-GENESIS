// Packs the heights of the whole Earth out of the open Terrain Tiles (docs/desktop.md): what a wider tile says already is not kept.
//
//   g++ -std=c++20 -O3 -march=native relief.cpp -lpng -o relief
//   relief wide CACHE OUT                    zooms 0-8 of the whole Earth
//   relief part CACHE OUT x y last           zooms 9 to `last` of the square 6/x/y, after `wide`
//   relief near CACHE OUT relief.bin LIST   tiles named in LIST (z x y a line, all of one zoom), on what the file so far gives there
//
// The pieces are joined by relief.py. Every tile is made from its wider neighbours as the application will have them, so mistakes do not add up.
#include "Shelf.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <png.h>
#include <string>
#include <thread>

using namespace genesis::relief;
namespace fs=std::filesystem;
namespace {

struct Key { int z=0, x=0, y=0; auto operator<=>(const Key&) const=default; };
std::string name(const Key& k) { return std::to_string(k.z)+"_"+std::to_string(k.x)+"_"+std::to_string(k.y); }
struct Raw { Field h; int by=0; bool there=false; };
struct Tile { Field h; int by=0; };
fs::path cache, out;

// What the scene asks the names of the sources for: 1 the sea floor of ETOPO1, 2 ArcticDEM, 4 others, 8 GMTED of a kilometre, 16 of 250 m.
int sources(const std::string& s) {
    int o=0; std::size_t p=0; while (p<s.size()) { auto e=s.find(',',p); if (e==s.npos) e=s.size(); while (p<e && s[p]==' ') ++p; const auto q=s.substr(p,e-p); p=e+1; if (q.empty()) continue;
        o|=q.starts_with("etopo") ? 1 : q.starts_with("pgdc") ? 2 : q.starts_with("gmted") ? (q.find("mea075")!=q.npos ? 16 : 8) : 4; } return o;
}
/// Downloads what is not in the folder yet: curl keeps hundreds of requests in the air.
std::map<Key,int> bring(const fs::path& dir,const std::vector<Key>& all) {
    fs::create_directories(dir); std::map<Key,int> by;
    const auto known=[&] { std::ifstream f(dir/"by.txt"); std::string line; while (std::getline(f,line)) { Key k; int code=0, n=0; if (std::sscanf(line.c_str(),"%d_%d_%d %d %n",&k.z,&k.x,&k.y,&code,&n)==4 && code==200) by[k]=sources(line.substr(std::size_t(n))); } };
    known();
    for (int turn=0;turn<8;++turn) {
        std::vector<Key> need; for (const auto& k:all) if (!by.count(k)) need.push_back(k); if (need.empty()) break; if (turn==7) { std::fprintf(stderr,"%zu tiles do not come, %s\n",need.size(),name(need[0]).c_str()); std::exit(3); }
        const auto list=(dir/"list.txt").string(); { std::ofstream f(list); for (const auto& k:need) f << "url = \"https://s3.amazonaws.com/elevation-tiles-prod/terrarium/" << k.z << '/' << k.x << '/' << k.y << ".png\"\noutput = \"" << (dir/(name(k)+".png")).string() << "\"\n"; }
        if (turn) std::this_thread::sleep_for(std::chrono::seconds(2*turn));
        [[maybe_unused]] const int said=std::system(("curl -s --parallel --parallel-max 100 --connect-timeout 20 --max-time 120 -K "+list+" -w '%{url.path} %{http_code} %header{x-amz-meta-x-imagery-sources}\\n' | sed -E 's#^/elevation-tiles-prod/terrarium/([0-9]+)/([0-9]+)/([0-9]+)\\.png #\\1_\\2_\\3 #' >> "+(dir/"by.txt").string()).c_str());
        known();
    }
    return by;
}
Field picture(const fs::path& f,int turn=0) {
    png_image i{}; i.version=PNG_IMAGE_VERSION; i.format=PNG_FORMAT_RGB; std::vector<std::uint8_t> b(N*N*3); bool good=png_image_begin_read_from_file(&i,f.c_str()) && i.width==N && i.height==N;
    if (good) { i.format=PNG_FORMAT_RGB; good=png_image_finish_read(&i,nullptr,b.data(),0,nullptr); }
    if (!good) {      // it came torn: once more
        std::fprintf(stderr,"%s: %s\n",f.c_str(),i.message); png_image_free(&i); if (turn>4) std::exit(3); auto s=f.stem().string(); std::replace(s.begin(),s.end(),'_','/');
        if (std::system(("curl -s --retry 5 -o "+f.string()+" https://s3.amazonaws.com/elevation-tiles-prod/terrarium/"+s+".png").c_str())) std::fprintf(stderr,"curl\n"); return picture(f,turn+1);
    }
    Field h(N*N); for (std::size_t p=0;p<h.size();++p) h[p]=b[3*p]*256+b[3*p+1]+b[3*p+2]/256.f-32768; return h;
}
double pixel(const Key& k) { const double lat=std::atan(std::sinh(3.14159265358979*(1-2*(k.y+.5)/std::ldexp(1.,k.z)))); return 40075016.7*std::cos(lat)/256/std::ldexp(1.,k.z); }

/// Shares of a pixel: the rounding, and the mean difference to the grown tile that is not worth a tile.
double kRound=.15, kSeen=.03;
struct Pack {
    const std::map<Key,Tile>& done; std::ofstream file; Model start; std::size_t tiles=0, bytes=0; double wrong=0, kept=0;
    const Tile& at(Key k) const { const int n=1<<k.z; k.x=(k.x+n)%n; k.y=std::clamp(k.y,0,n-1); const auto i=done.find(k); if (i==done.end()) { std::fprintf(stderr,"%s is not there\n",name(k).c_str()); std::exit(3); } return i->second; }
    Field grown(const Key& k) const {
        const Key up{k.z-1,k.x>>1,k.y>>1}; const Field* near[3][3]={}; for (int j=0;j<2;++j) for (int i=0;i<2;++i) { const int a=i ? (k.x&1 ? 1 : -1) : 0, b=j ? (k.y&1 ? 1 : -1) : 0; near[b+1][a+1]=&at({up.z,up.x+a,up.y+b}).h; }
        return grow([&](int x,int y) { const int a=x<0 ? 0 : x<N ? 1 : 2, b=y<0 ? 0 : y<N ? 1 : 2; return (*near[b][a])[std::size_t((y&255)*N+(x&255))]; },k.x&1,k.y&1,k.z);
    }
    /// What the application will have; a tile of its own goes into the file too.
    Tile make(const Key& k,Field h,int by,bool mine) {
        const double px=pixel(k); if (k.z>9) mend(h,px);
        const bool wide=k.z<1; const Field g=wide ? Field(N*N,0.f) : grown(k); double sum=0; int coast=0;
        for (int y=0;y<N;++y) for (int x=0;x<N;++x) { const std::size_t i=std::size_t(y*N+x); coast+=wet(h[i],k.z)!=wet(g[i],k.z); if (k.z<9 || !wet(h[i],k.z)) sum+=double(h[i]-g[i])*(h[i]-g[i]); }
        if (!wide && std::sqrt(sum/(N*N))<kSeen*px && coast<200) return {g,by|32};      // 32: grown
        const auto b=write(h,g,k.z,float(std::max((k.z<9 ? .1 : kRound)*px,.25)),start); Tile t{read(b.data(),b.size(),g,k.z,start),by}; if (!mine) return t;
        const auto& r=t.h; for (std::size_t i=0;i<r.size();++i) if (!wet(h[i],k.z)) wrong+=(r[i]-h[i])*double(r[i]-h[i])/px/px, ++kept;
        const std::uint32_t head[4]={std::uint32_t(k.z),std::uint32_t(k.x),std::uint32_t(k.y),std::uint32_t(b.size())}; const char flag=char(by); file.write(reinterpret_cast<const char*>(head),16); file.write(&flag,1); file.write(reinterpret_cast<const char*>(b.data()),std::streamsize(b.size())); ++tiles; bytes+=b.size()+17; return t;
    }
};

} // namespace

int main(int n,char** v) {
    if (n<4) return 2;
    cache=v[2]; out=v[3]; fs::create_directories(out); if (const char* q=std::getenv("ROUND")) kRound=std::atof(q); if (const char* q=std::getenv("SEEN")) kSeen=std::atof(q);
    std::map<Key,Tile> done;
    if (std::string(v[1])=="wide") {
        const auto dir=cache/"wide"; Pack p{done,std::ofstream(out/"wide.part",std::ios::binary)};
        for (int z=0;z<9;++z) {
            const int w=1<<z; std::vector<Key> all; for (int x=0;x<w;++x) for (int y=0;y<w;++y) all.push_back({z,x,y}); const auto by=bring(dir,all);
            if (z<8) { for (const auto& k:all) done[k]=p.make(k,picture(dir/(name(k)+".png")),by.at(k),true); std::erase_if(done,[&](const auto& t) { return t.first.z<z; }); std::printf("zoom %d: %zu tiles, %zu bytes\n",z,p.tiles,p.bytes); std::fflush(stdout); continue; }
            // Seventeen gigabytes of numbers: every one goes to the disk at once, for the squares.
            std::vector<std::thread> hands; for (int q=0;q<4;++q) hands.emplace_back([&,q] {
                Pack own{done,std::ofstream(out/("wide"+std::to_string(q)+".part"),std::ios::binary)}; std::ofstream d(cache/("done8_"+std::to_string(q)),std::ios::binary);
                for (int x=q*w/4;x<(q+1)*w/4;++x) for (int y=0;y<w;++y) { const Key k{z,x,y}; const Tile t=own.make(k,picture(dir/(name(k)+".png")),by.at(k),true); d.put(char(t.by)); d.write(reinterpret_cast<const char*>(t.h.data()),N*N*4); }
                std::printf("zoom 8, %d: %zu bytes\n",q,own.bytes); std::fflush(stdout);
            });
            for (auto& h:hands) h.join();
        }
        p.file.close(); for (int q=0;q<4;++q) fs::rename(out/("wide"+std::to_string(q)+".part"),out/("wide"+std::to_string(q)+".bin")); fs::rename(out/"wide.part",out/"wide.bin"); return 0;
    }
    if (std::string(v[1])=="near") {      // tiles of one more zoom, on what the application would grow there from the file so far
        Shelf had; if (n<6 || !had.open(v[4])) return 2; std::vector<Key> all; { std::ifstream f(v[5]); Key k; while (f >> k.z >> k.x >> k.y) all.push_back(k); }
        const auto dir=cache/"near"; const auto by=bring(dir,all); const auto to=std::string("near")+std::to_string(all.at(0).z); Pack p{done,std::ofstream(out/(to+".part"),std::ios::binary)};
        for (const auto& k:all) {
            done.clear(); const int w=1<<(k.z-1); for (int j=-1;j<2;++j) for (int i=-1;i<2;++i) { const Key q{k.z-1,((k.x>>1)+i+w)%w,std::clamp((k.y>>1)+j,0,w-1)}; const auto t=had.tile(q.z,q.x,q.y); done[q]={t->h,t->by}; }
            p.make(k,picture(dir/(name(k)+".png")),by.at(k),true);
        }
        p.file.close(); fs::rename(out/(to+".part"),out/(to+".bin")); std::printf("%s: %zu tiles %zu bytes error %.4f of a pixel\n",to.c_str(),p.tiles,p.bytes,std::sqrt(p.wrong/std::max(p.kept,1.))); return 0;
    }
    const int X=std::atoi(v[4]), Y=std::atoi(v[5]), last=std::atoi(v[6]); const std::string own="6_"+std::to_string(X)+"_"+std::to_string(Y); const auto dir=cache/own;
    // Zoom 8 around the square, out of the file `wide` left.
for (int x=4*X-1;x<4*X+5;++x) { const int a=(x+256)%256; std::ifstream f(cache/("done8_"+std::to_string(a/64)),std::ios::binary); for (int y=std::max(4*Y-1,0);y<std::min(4*Y+5,256);++y) { Tile t; t.h.resize(N*N); f.seekg((std::streamoff(a%64)*256+y)*(N*N*4+1)); t.by=f.get(); f.read(reinterpret_cast<char*>(t.h.data()),N*N*4); if (!f) { std::fprintf(stderr,"no zoom 8\n"); return 3; } done[{8,a,y}]=std::move(t); } }
    Pack p{done,std::ofstream(out/(own+".part"),std::ios::binary)}; std::map<Key,bool> land; for (const auto& [k,t]:done) land[k]=(t.by&~33)!=0;
    for (int z=9;z<=last;++z) {
        const int s=1<<(z-6), w=1<<z; std::vector<Key> all; const auto mine=[&](const Key& k) { return k.x>=X*s && k.x<X*s+s && k.y>=Y*s && k.y<Y*s+s; };
        for (int x=X*s-1;x<=X*s+s;++x) for (int y=std::max(Y*s-1,0);y<=std::min(Y*s+s,w-1);++y) { const Key k{z,(x+w)%w,y}; if (land[{z-1,k.x>>1,k.y>>1}]) all.push_back(k); else { const int by=p.at({z-1,k.x>>1,k.y>>1}).by|32; done[k]={p.grown(k),by}; land[k]=false; } }
        const auto by=bring(dir,all);
        for (const auto& k:all) { const auto f=dir/(name(k)+".png"); Field h=picture(f); land[k]=(by.at(k)&~1)!=0 && std::any_of(h.begin(),h.end(),[](float q) { return q!=0; }); done[k]=p.make(k,std::move(h),by.at(k),mine(k)); fs::remove(f); }
        std::erase_if(done,[&](const auto& t) { return t.first.z<z; });
    }
    p.file.close(); fs::rename(out/(own+".part"),out/(own+".bin")); fs::remove_all(dir); std::printf("%s %zu tiles %zu bytes error %.4f of a pixel\n",own.c_str(),p.tiles,p.bytes,std::sqrt(p.wrong/std::max(p.kept,1.))); return 0;
}
