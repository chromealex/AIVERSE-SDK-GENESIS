// Pictures packed for a phone (Etc2.h): what a card reads out of the bytes must be the picture that went in. The reader here follows the Khronos data format
// specification, 1.3, chapter 21; the bytes were also read back once by a browser (Dec 25 2026), which found the same.
#include "examples/world/Etc2.h"
#include <array>
#include <cstdio>
#include <functional>
#include <random>

using namespace genesis::world;
namespace {
using Square=std::array<std::uint8_t,64>;
int bits(std::uint64_t v, int high, int low) { return int(v>>low&((1ull<<(high-low+1))-1)); }
int turned(int v) { return v>3 ? v-8 : v; }
/// 0: two halves of four bits, 1: of five and their difference, 2: a plane, 3: a form this packer never writes.
int read(const std::uint8_t* from, Square& out) {
    std::uint64_t a=0, v=0; for (int i=0;i<8;++i) { a=a<<8|from[i]; v=v<<8|from[8+i]; }
    for (int n=0;n<16;++n) out[std::size_t(((n&3)*4+(n>>2))*4+3)]=std::uint8_t(etc2::clamp8(bits(a,63,56)+etc2::kSteps[bits(a,51,48)][bits(a,47-3*n,45-3*n)]*bits(a,55,52)));
    int base[2][3]; const bool close=bits(v,33,33);
    if (close) for (int c=0;c<3;++c) {
        const int p=bits(v,63-8*c,59-8*c), q=p+turned(bits(v,58-8*c,56-8*c)); base[0][c]=p<<3|p>>2; base[1][c]=q<<3|q>>2; if (q>=0 && q<32) continue;
        if (c<2) return 3;
        const int o[3]{bits(v,62,57),bits(v,56,56)<<6|bits(v,54,49),bits(v,48,48)<<5|bits(v,44,43)<<3|bits(v,41,39)}, h[3]{bits(v,38,34)<<1|bits(v,32,32),bits(v,31,25),bits(v,24,19)}, w[3]{bits(v,18,13),bits(v,12,6),bits(v,5,0)};
        for (int k=0;k<3;++k) { const auto wide=[&](int e) { return k==1 ? e<<1|e>>6 : e<<2|e>>4; }; const int O=wide(o[k]), H=wide(h[k]), W=wide(w[k]); for (int y=0;y<4;++y) for (int x=0;x<4;++x) out[std::size_t((y*4+x)*4+k)]=std::uint8_t(etc2::clamp8((x*(H-O)+y*(W-O)+4*O+2)>>2)); }
        return 2;
    } else for (int c=0;c<3;++c) { base[0][c]=bits(v,63-8*c,60-8*c)*17; base[1][c]=bits(v,59-8*c,56-8*c)*17; }
    for (int n=0;n<16;++n) { const int x=n>>2, y=n&3, s=bits(v,32,32) ? y>>1 : x>>1, k=etc2::kShades[bits(v,39-3*s,37-3*s)][bits(v,n,n)]*(bits(v,16+n,16+n) ? -1 : 1); for (int c=0;c<3;++c) out[std::size_t((y*4+x)*4+c)]=std::uint8_t(etc2::clamp8(base[s][c]+k)); }
    return close;
}
}
int main() {
    std::mt19937 dice(5); const auto random=[&](int most) { return int(dice()%unsigned(most+1)); }; bool ok=true; int forms[4]{};
    // Mean fault of a texel's channel, over many squares of a kind.
    const auto check=[&](const char* name, double most, double mostAlpha, const std::function<void(Square&)>& paint) {
        double wrong=0, veil=0; const int many=4000;
        for (int i=0;i<many;++i) { Square in{}, got{}; paint(in); std::uint8_t packed[16]; etc2::block(in.data(),packed); ++forms[read(packed,got)]; for (std::size_t k=0;k<64;++k) { const double d=double(in[k])-got[k]; (k%4==3 ? veil : wrong)+=d*d; } }
        wrong=std::sqrt(wrong/(many*48.)); veil=std::sqrt(veil/(many*16.)); const bool good=wrong<=most && veil<=mostAlpha; ok&=good; std::printf("%s %s: colour %.2f of %.1f, alpha %.2f of %.1f\n",good ? "ok  " : "FAIL",name,wrong,most,veil,mostAlpha);
    };
    const auto put=[](Square& s, int x, int y, int r, int g, int b, int a) { auto* p=&s[std::size_t((y*4+x)*4)]; p[0]=std::uint8_t(etc2::clamp8(r)); p[1]=std::uint8_t(etc2::clamp8(g)); p[2]=std::uint8_t(etc2::clamp8(b)); p[3]=std::uint8_t(etc2::clamp8(a)); };
    check("one colour",3,0,[&](Square& s) { const int r=random(255), g=random(255), b=random(255), a=random(255); for (int y=0;y<4;++y) for (int x=0;x<4;++x) put(s,x,y,r,g,b,a); });
    check("an even run of colours",2.5,4,[&](Square& s) { int o[3], h[3], w[3]; for (int c=0;c<3;++c) { o[c]=60+random(130); h[c]=random(24)-12; w[c]=random(24)-12; } const int a=60+random(130); for (int y=0;y<4;++y) for (int x=0;x<4;++x) put(s,x,y,o[0]+x*h[0]+y*w[0],o[1]+x*h[1]+y*w[1],o[2]+x*h[2]+y*w[2],a+x*9-y*4); });
    check("grain of one hue",9,1,[&](Square& s) { const int r=40+random(170), g=40+random(170), b=40+random(170); for (int y=0;y<4;++y) for (int x=0;x<4;++x) { const int k=random(60)-30; put(s,x,y,r+k,g+k,b+k,255); } });
    check("an edge",12,8,[&](Square& s) { int c[2][3]; for (auto& q:c) for (int& e:q) e=random(255); const bool lies=random(1); for (int y=0;y<4;++y) for (int x=0;x<4;++x) { const auto& q=c[(lies ? y : x)>1]; put(s,x,y,q[0],q[1],q[2],(lies ? y : x)>1 ? 255 : 0); } });
    for (int i=0;i<3;++i) if (!forms[i]) { std::printf("FAIL a form was never written: %d\n",i); ok=false; }
    if (forms[3]) { std::printf("FAIL %d squares in a form that was not meant\n",forms[3]); ok=false; }
    return ok ? 0 : 1;
}
