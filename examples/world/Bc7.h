#pragma once
// Pictures of a planet in a quarter of the memory: BC7, mode 6 only, one line of sixteen colours in each square of 4 by 4 texels.
// Seven bits and a shared one for every end of the line, so smooth seas and skies keep their steps; no search, a picture of 4096 x 2048
// takes a few tenths of a second. RGBA8 comes in, the levels of the texture come out, all of them, for the engine makes none for such a format.
//
//   Bc7 p(w,h);  p.add(x,y,pw,ph,rgba) for every square of the picture;  p.bytes(), p.size(): all levels, the largest first
//
// A card that does not know BC7 but ETC2, a phone's, gets that (Etc2.h): fits() finds out, what is packed after it is packed so. Until Dec 25 2026 such pictures lay
// there plain, four times as large, and nobody saw it: the count was made on a card with BC7.
//
// A large one holds the page for a second. So the page has its pictures packed by a worker (Worker.cpp, world_press; world.js, presser) and lays the levels
// here with ready() before it hands over the picture itself: the next whole picture of that size takes them as they are.
//
// Squares are of any size that is a power of two not less than 8, at multiples of it; the last ones of a row or column may be cut by the edge.
#include "Etc2.h"
#include "engine/gfx/Gfx.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <set>
#include <utility>
#include <vector>

namespace genesis::world {

class Bc7 {
public:
    Bc7(int w, int h, bool etc=phone) : w_(w), h_(h), etc_(etc) {
        std::size_t size=0; levels_=levelsOf(w,h,size); out_.resize(size);
    }
    int levels() const { return int(levels_.size()); }
    const std::uint8_t* bytes() const { return out_.data(); }
    std::size_t size() const { return out_.size(); }
    /// The texture, once all squares are in; the bytes may go after it.
    aiverse::gfx::TextureHandle texture(aiverse::gfx::Device& dev, const char* label, bool repeat=false) {
        finish(); return texture(dev,w_,h_,levels_,out_.data(),etc_,label,repeat);
    }
    /// The levels of a picture of w x h, one after another, packed for this card; they stay the caller's. None: what was given before is forgotten.
    static void ready(int w, int h, const std::uint8_t* p, std::size_t size) { ready_={w,h,p,size}; }
    /// The texture of what is ready, if it is of this size; else an empty one.
    static aiverse::gfx::TextureHandle taken(aiverse::gfx::Device& dev, int w, int h, const char* label, bool repeat=false) {
        if (!ready_.p || ready_.w!=w || ready_.h!=h || !fits(dev)) return {};
        std::size_t size=0; const auto levels=levelsOf(w,h,size); const auto r=ready_; ready_.p=nullptr; return size==r.size ? texture(dev,w,h,levels,r.p,phone,label,repeat) : aiverse::gfx::TextureHandle{};
    }
    static bool fits(const aiverse::gfx::Device& dev) { const bool bc=dev.supports(aiverse::gfx::PixelFormat::BC7); phone=!bc && dev.supports(aiverse::gfx::PixelFormat::ETC2_RGBA8); return bc || phone; }
    /// What the card knows: 1 BC7, 2 ETC2, 0 neither.
    static int card(const aiverse::gfx::Device& dev) { return !fits(dev) ? 0 : phone ? 2 : 1; }
    inline static bool phone=false;
    /// A whole picture at once: packed where the card knows how, else plain, with levels in both cases.
    static aiverse::gfx::TextureHandle picture(aiverse::gfx::Device& dev, int w, int h, const std::uint8_t* rgba, const char* label, bool repeat=false) {
        if (const auto t=taken(dev,w,h,label,repeat); t.valid()) return t;
        if (!rgba) return {};
        if (w>=1024 && fits(dev)) { Bc7 p(w,h); p.add(0,0,w,h,rgba); if (const auto t=p.texture(dev,label,repeat); t.valid()) return t; }
        aiverse::gfx::TextureDesc d; d.width=w; d.height=h; d.data=rgba; d.mipmaps=true; d.repeat=repeat; d.label=label; return dev.createTexture(d);
    }
    int width() const { return w_; }
    int height() const { return h_; }

    void add(int x, int y, int w, int h, const std::uint8_t* rgba) {
        if (seen_.insert({x,y}).second) covered_+=std::size_t(w)*std::size_t(h);
        // A square goes down with its own texels only: the means of 2 by 2 never cross its edge while its side is even.
        std::vector<std::uint8_t> own; const std::uint8_t* from=rgba; std::size_t level=0; int side=1; while (side<std::max(w,h)) side*=2;
        for (;;) {
            blocks(level,x,y,w,h,from);
            if (level+1>=levels_.size()) return;
            if (side<=8 && (w<w_ || h<h_)) { keep(level,x,y,w,h,from); return; }
            const Level& next=levels_[level+1]; const int nx=x/2, ny=y/2, nw=std::min(std::max(w/2,1),next.w-nx), nh=std::min(std::max(h/2,1),next.h-ny); if (nw<1 || nh<1) return;
            std::vector<std::uint8_t> half=down(from,w,h,nw,nh); own.swap(half); from=own.data(); x=nx; y=ny; w=nw; h=nh; ++level; side/=2;
        }
    }
    /// Every texel has come, in whatever order and however often.
    bool whole() const { return covered_>=std::size_t(w_)*std::size_t(h_); }
    /// After the last square: the smallest levels, from what the squares have left.
    void finish() {
        if (tail_.empty()) return; const Level& l=levels_[tailLevel_]; std::vector<std::uint8_t> now=std::move(tail_); int w=l.w, h=l.h;
        for (std::size_t i=tailLevel_+1;i<levels_.size();++i) { const Level& n=levels_[i]; now=down(now.data(),w,h,n.w,n.h); w=n.w; h=n.h; blocks(i,0,0,w,h,now.data()); }
    }

    /// One square of 4 by 4, RGBA8, sixteen bytes out.
    static void block(const std::uint8_t* p, std::uint8_t* out) {
        // The line goes through the mean along the longest way of the colours; two steps of a power iteration from the diagonal of the box find it.
        float mean[4]{}, low[4]{255,255,255,255}, high[4]{};
        for (int i=0;i<16;++i) for (int c=0;c<4;++c) { const float v=p[i*4+c]; mean[c]+=v; low[c]=std::min(low[c],v); high[c]=std::max(high[c],v); }
        for (float& m:mean) m/=16;
        float s[10]{}; for (int i=0;i<16;++i) { float d[4]; for (int c=0;c<4;++c) d[c]=p[i*4+c]-mean[c]; int k=0; for (int a=0;a<4;++a) for (int b=a;b<4;++b) s[k++]+=d[a]*d[b]; }
        float axis[4]; for (int c=0;c<4;++c) axis[c]=high[c]-low[c];
        // The signs of the box's diagonal: green tells which way the others go.
        if (s[1]<0) axis[0]=-axis[0];
        if (s[5]<0) axis[2]=-axis[2];
        if (s[6]<0) axis[3]=-axis[3];
        for (int turn=0;turn<3;++turn) {
            const float a=axis[0], b=axis[1], c=axis[2], d=axis[3]; const float q[4]{s[0]*a+s[1]*b+s[2]*c+s[3]*d,s[1]*a+s[4]*b+s[5]*c+s[6]*d,s[2]*a+s[5]*b+s[7]*c+s[8]*d,s[3]*a+s[6]*b+s[8]*c+s[9]*d};
            const float most=std::max({std::abs(q[0]),std::abs(q[1]),std::abs(q[2]),std::abs(q[3])}); if (most<1e-6f) break;
            for (int k=0;k<4;++k) axis[k]=q[k]/most;
        }
        const float length=axis[0]*axis[0]+axis[1]*axis[1]+axis[2]*axis[2]+axis[3]*axis[3]; float first=0, last=0;
        if (length>0) { first=1e9f; last=-1e9f; for (int i=0;i<16;++i) { float t=0; for (int c=0;c<4;++c) t+=(p[i*4+c]-mean[c])*axis[c]; t/=length; first=std::min(first,t); last=std::max(last,t); } }
        float ends[2][4]; for (int c=0;c<4;++c) { ends[0][c]=mean[c]+axis[c]*first; ends[1][c]=mean[c]+axis[c]*last; }
        std::array<int,16> index{}; int e[2][4], bit[2]; static constexpr int kWeights[16]={0,4,9,13,17,21,26,30,34,38,43,47,51,55,60,64};
        for (int round=0;round<2;++round) {
            for (int k=0;k<2;++k) {         // seven bits a channel and the lowest one for all four: the better of the two
                float best=1e30f; for (int low1=0;low1<2;++low1) { int v[4]; float wrong=0; for (int c=0;c<4;++c) { v[c]=std::clamp(int((ends[k][c]-float(low1))*.5f+.5f),0,127); const float d=float(v[c]*2+low1)-ends[k][c]; wrong+=d*d; } if (wrong<best) { best=wrong; bit[k]=low1; std::copy(v,v+4,e[k]); } }
            }
            float a[4], d[4], n=0; for (int c=0;c<4;++c) { a[c]=float(e[0][c]*2+bit[0]); d[c]=float(e[1][c]*2+bit[1])-a[c]; n+=d[c]*d[c]; }
            for (int i=0;i<16;++i) { float t=0; for (int c=0;c<4;++c) t+=(p[i*4+c]-a[c])*d[c]; index[std::size_t(i)]=n>0 ? std::clamp(int(t/n*15+.5f),0,15) : 0; }
            if (round) break;
            // The ends anew, by least squares for the steps that were taken.
            float aa=0, ab=0, bb=0, x[4]{}, y[4]{}; for (int i=0;i<16;++i) { const float w=kWeights[index[std::size_t(i)]]/64.f, v=1-w; aa+=v*v; ab+=v*w; bb+=w*w; for (int c=0;c<4;++c) { x[c]+=v*p[i*4+c]; y[c]+=w*p[i*4+c]; } }
            const float det=aa*bb-ab*ab; if (det<1e-4f) break;
            for (int c=0;c<4;++c) { ends[0][c]=std::clamp((bb*x[c]-ab*y[c])/det,0.f,255.f); ends[1][c]=std::clamp((aa*y[c]-ab*x[c])/det,0.f,255.f); }
        }
        if (index[0]>7) { for (int& i:index) i=15-i; for (int c=0;c<4;++c) std::swap(e[0][c],e[1][c]); std::swap(bit[0],bit[1]); }      // the first step is written without its highest bit
        std::uint64_t word[2]{}; int at=0; const auto put=[&](std::uint64_t v, int bits) { if (at<64) { word[0]|=v<<at; if (at+bits>64) word[1]|=v>>(64-at); } else word[1]|=v<<(at-64); at+=bits; };
        put(64,7); for (int c=0;c<4;++c) { put(std::uint64_t(e[0][c]),7); put(std::uint64_t(e[1][c]),7); } put(std::uint64_t(bit[0]),1); put(std::uint64_t(bit[1]),1);
        for (int i=0;i<16;++i) put(std::uint64_t(index[std::size_t(i)]),i ? 4 : 3);
        std::memcpy(out,word,16);
    }

private:
    struct Level { int w, h; std::size_t at; };
    struct Ready { int w, h; const std::uint8_t* p; std::size_t size; }; inline static Ready ready_{0,0,nullptr,0};
    static std::vector<Level> levelsOf(int w, int h, std::size_t& size) {
        std::vector<Level> o; size=0; for (int x=w,y=h;;x=std::max(x/2,1),y=std::max(y/2,1)) { o.push_back({x,y,size}); size+=std::size_t((x+3)/4)*std::size_t((y+3)/4)*16; if (x==1 && y==1) return o; }
    }
    static aiverse::gfx::TextureHandle texture(aiverse::gfx::Device& dev, int w, int h, const std::vector<Level>& levels, const std::uint8_t* p, bool etc, const char* label, bool repeat) {
        std::vector<const void*> at; std::vector<std::size_t> sizes; for (const Level& l:levels) { at.push_back(p+l.at); sizes.push_back(std::size_t((l.w+3)/4)*std::size_t((l.h+3)/4)*16); }
        aiverse::gfx::TextureDesc d; d.width=w; d.height=h; d.format=etc ? aiverse::gfx::PixelFormat::ETC2_RGBA8 : aiverse::gfx::PixelFormat::BC7; d.repeat=repeat; d.levelCount=int(at.size()); d.levelData=at.data(); d.levelSize=sizes.data(); d.label=label; return dev.createTexture(d);
    }
    static std::vector<std::uint8_t> down(const std::uint8_t* p, int w, int h, int nw, int nh) {
        std::vector<std::uint8_t> o(std::size_t(nw)*std::size_t(nh)*4);
        for (int y=0;y<nh;++y) { const auto* a=p+std::size_t(std::min(2*y,h-1))*w*4; const auto* b=p+std::size_t(std::min(2*y+1,h-1))*w*4; auto* to=o.data()+std::size_t(y)*nw*4;
            for (int x=0;x<nw;++x) { const int i=std::min(2*x,w-1)*4, j=std::min(2*x+1,w-1)*4; for (int c=0;c<4;++c) to[x*4+c]=std::uint8_t((a[i+c]+a[j+c]+b[i+c]+b[j+c]+2)/4); } }
        return o;
    }
    void blocks(std::size_t level, int x, int y, int w, int h, const std::uint8_t* p) {
        const Level& l=levels_[level]; const int wide=(l.w+3)/4; std::uint8_t q[64];
        for (int j=0;j<h;j+=4) for (int i=0;i<w;i+=4) {
            for (int b=0;b<4;++b) for (int a=0;a<4;++a) std::memcpy(q+(b*4+a)*4,p+(std::size_t(std::min(j+b,h-1))*w+std::min(i+a,w-1))*4,4);
            auto* to=out_.data()+l.at+(std::size_t((y+j)/4)*wide+(x+i)/4)*16; if (etc_) etc2::block(q,to); else block(q,to);
        }
    }
    void keep(std::size_t level, int x, int y, int w, int h, const std::uint8_t* p) {
        const Level& l=levels_[level]; if (tail_.empty()) { tailLevel_=level; tail_.resize(std::size_t(l.w)*l.h*4); }
        if (level!=tailLevel_) return;
        for (int j=0;j<h;++j) std::memcpy(tail_.data()+(std::size_t(y+j)*l.w+x)*4,p+std::size_t(j)*w*4,std::size_t(w)*4);
    }
    std::set<std::pair<int,int>> seen_; std::size_t covered_=0;
    int w_, h_; bool etc_; std::vector<Level> levels_; std::vector<std::uint8_t> out_, tail_; std::size_t tailLevel_=0;
};

} // namespace genesis::world
