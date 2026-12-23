#pragma once
// What the application has of the Earth, read tile by tile out of two files (docs/desktop.md): heights (Relief.h) and towns (Towns.h).
//
//   the pieces of the packers one after another, each tile behind its head of 17 bytes; then for all tiles in the order of their keys: the keys
//   (u32: zoom, x, y as 4, 14, 14 bits), where they begin (u64), sizes (u32), a byte each; then the number of tiles (u32) and "RLF2". relief.py joins them
#include "Relief.h"
#include "Towns.h"
#include <cstring>
#include <fcntl.h>
#include <future>
#include <list>
#include <memory>
#include <mutex>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <unordered_map>

namespace genesis {

class Packed {
public:
    struct Piece { const std::uint8_t* at=nullptr; std::size_t size=0; int mark=0; explicit operator bool() const { return at; } };
    Packed()=default; Packed(const Packed&)=delete; ~Packed() { if (data) munmap(const_cast<std::uint8_t*>(data),size); }
    bool open(const char* path) {
        const int f=::open(path,O_RDONLY); struct stat s{}; if (f<0 || fstat(f,&s) || s.st_size<8) { if (f>=0) ::close(f); return false; }
        void* p=mmap(nullptr,std::size_t(s.st_size),PROT_READ,MAP_PRIVATE,f,0); ::close(f); if (p==MAP_FAILED) return false; data=static_cast<const std::uint8_t*>(p); size=std::size_t(s.st_size);
        std::memcpy(&count,data+size-8,4); const auto n=std::size_t(count); if (std::memcmp(data+size-4,"RLF2",4) || n*17+8>size) { count=0; return false; }
        keys=size-8-17*n; places=keys+4*n; sizes=places+8*n; marks=sizes+4*n; return true;
    }
    static std::uint32_t key(int z,int x,int y) { return std::uint32_t(z)<<28|std::uint32_t(x)<<14|std::uint32_t(y); }
    Piece find(int z,int x,int y) const {
        if (z>14) return {}; const auto k=key(z,x,y); long a=0, b=long(count)-1;
        while (a<=b) {
            const long m=(a+b)/2; std::uint32_t q; std::memcpy(&q,data+keys+4*std::size_t(m),4); if (q<k) { a=m+1; continue; } if (q>k) { b=m-1; continue; }
            std::uint64_t from; std::uint32_t much; std::memcpy(&from,data+places+8*std::size_t(m),8); std::memcpy(&much,data+sizes+4*std::size_t(m),4); return from+much<=keys ? Piece{data+from,much,data[marks+std::size_t(m)]} : Piece{};
        }
        return {};
    }
private:
    const std::uint8_t* data=nullptr; std::size_t size=0, keys=0, places=0, sizes=0, marks=0; std::uint32_t count=0;
};

namespace relief {

class Shelf {
public:
    struct Tile { Field h; int by=0; bool kept=false; int from=0; };      // by: the sources (relief.cpp); from: the zoom of the nearest kept tile
    using Held=std::shared_ptr<const Tile>;
    explicit Shelf(std::size_t most=700) : most(most) {}
    bool open(const char* path) { return file.open(path); }
    /// Grown from the wider ones where it is not kept. From any thread.
    Held tile(int z,int x,int y) {
        const int n=1<<z; x=(x%n+n)%n; y=std::clamp(y,0,n-1); const auto k=std::uint64_t(z)<<32|Packed::key(0,x,y); std::promise<Held> own; std::shared_future<Held> there;
        {
            const std::lock_guard hold(lock); auto& s=all[k]; s.used=++clock; if (s.tile.valid()) there=s.tile; else s.tile=own.get_future().share();
            while (all.size()>most) { auto old=all.end(); for (auto i=all.begin();i!=all.end();++i) if (i->second.used+64<clock && (old==all.end() || i->second.used<old->second.used)) old=i; if (old==all.end()) break; all.erase(old); }
        }
        if (there.valid()) return there.get();      // a wider tile never waits for a finer one: no ring
        Held t=make(z,x,y); own.set_value(t); return t;
    }
private:
    struct Slot { std::shared_future<Held> tile; std::uint64_t used=0; };
    Held make(int z,int x,int y) {
        auto t=std::make_shared<Tile>(); const auto kept=file.find(z,x,y); Field g(N*N,0.f);
        if (z) {
            Held near[3][3]; for (int j=0;j<2;++j) for (int k=0;k<2;++k) { const int a=k ? (x&1 ? 1 : -1) : 0, b=j ? (y&1 ? 1 : -1) : 0; near[b+1][a+1]=tile(z-1,(x>>1)+a,(y>>1)+b); }
            const float* at[3][3]={}; for (int j=0;j<3;++j) for (int k=0;k<3;++k) if (near[j][k]) at[j][k]=near[j][k]->h.data();
            g=grow([&](int p,int q) { return at[q<0 ? 0 : q<N ? 1 : 2][p<0 ? 0 : p<N ? 1 : 2][(q&255)*N+(p&255)]; },x&1,y&1,z); const Tile& up=*near[1][1]; t->by=up.by; t->from=up.from;
        }
        if (kept && kept.size>=5) { t->h=read(kept.at,kept.size,g,z,Model{}); t->by=kept.mark; t->from=z; t->kept=true; } else t->h=std::move(g);
        return t;
    }
    Packed file; std::size_t most; std::mutex lock; std::uint64_t clock=0; std::unordered_map<std::uint64_t,Slot> all;
};

/// The names planet/Heights.h knows a source by; what is grown beyond the measurements counts as measured no finer.
inline std::string named(const Shelf::Tile& t,int z) {
    int by=t.by; if (z>10 && !t.kept && (by&~1)) { by&=~1; if (t.from<10) by&=~2; if (!by) by=4; }
    std::string s; const auto add=[&](int bit,const char* w) { if (by&bit) s+=(s.empty() ? "" : ", ")+std::string(w); }; add(1,"etopo1"); add(2,"pgdc"); add(4,"srtm"); add(8,"gmted"); add(16,"gmted_mea075"); return s;
}

} // namespace relief

namespace towns {

/// Tiles of the map as Overture gives them, with what the scene reads.
class Shelf {
public:
    enum Kind { None, Whole, Light };
    bool open(const char* path) { if (!file.open(path)) return false; for (int k=0;k<4;++k) { const auto p=file.find(0,k,0); start[std::size_t(k)]=habits(p.at,p.size); } return true; }
    /// theme 0 houses, 1 ways (zoom 14), 2 the ground (13) and the water of the shores (11)
    Kind tile(int theme,int z,int x,int y,std::string& o) {
        o.clear(); if (theme<2 ? z!=14 : z!=13 && z!=11) return None; const std::size_t k=z==14 ? 0 : z==13 ? 2 : 3;
        if (const auto p=file.find(z,x,y)) { o=Tiled::make(read(p.at,p.size,start[k]),theme); return Whole; }
        if (z==11) return None; const int s=z-10, w=1<<s; const auto b=block(x>>s,y>>s); if (!b) return None;
        Tile t=(z==14 ? b->towns : b->grounds)[std::size_t((y&(w-1))*w+(x&(w-1)))]; if (empty(t)) return None; build(t,unsigned(x)*73856093u^unsigned(y)*19349663u^1u); o=Tiled::make(t,theme); return Light;
    }
private:
    std::shared_ptr<const Block> block(int x,int y) {
        const auto k=Packed::key(10,x,y); { const std::lock_guard hold(lock); for (auto i=last.begin();i!=last.end();++i) if (i->first==k) { last.splice(last.begin(),last,i); return last.front().second; } }
        const auto p=file.find(10,x,y); const auto b=p ? std::make_shared<const Block>(towns::block(p.at,p.size,start[1])) : nullptr; const std::lock_guard hold(lock); last.emplace_front(k,b); if (last.size()>12) last.pop_back(); return b;
    }
    Packed file; Model start[4]; std::mutex lock; std::list<std::pair<std::uint32_t,std::shared_ptr<const Block>>> last;
};

} // namespace towns
} // namespace genesis
