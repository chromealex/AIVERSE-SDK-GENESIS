#pragma once
// Pictures as PNG bytes for the bodies games load (src/GameGlb.h): 8 bits a channel, 3 or 4 channels, sRGB or data alike.
//
// The best of four row filters, runs of one byte, and a Huffman code made for the picture. No search for longer
// matches: hides and leaves are noise, where it finds nothing. Same pixels, same bytes, on every machine.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::genesis::png {
namespace detail {

struct Bits {   // deflate's bit order: least significant first
    std::string out;
    std::uint64_t hold=0;
    int n=0;
    void put(std::uint32_t v,int bits) {
        hold|=std::uint64_t(v)<<n;
        for (n+=bits;n>=8;n-=8,hold>>=8) out.push_back(char(hold&255));
    }
    void flush() { if (n>0) { out.push_back(char(hold&255)); hold=0; n=0; } }
};

// Code lengths of a Huffman code no longer than `most` bits.
inline std::vector<std::uint8_t> lengths(std::vector<std::uint64_t> count,int most) {
    const std::size_t n=count.size();
    std::vector<std::uint8_t> len(n,0);
    for (;;) {
        using Item=std::pair<std::uint64_t,std::size_t>;
        std::priority_queue<Item,std::vector<Item>,std::greater<>> heap;
        std::vector<std::size_t> up(2*n,0);
        for (std::size_t i=0;i<n;++i) if (count[i]) heap.push({count[i],i});
        if (heap.empty()) return len;
        if (heap.size()==1) { len[heap.top().second]=1; return len; }
        std::size_t next=n;
        while (heap.size()>1) {
            const auto a=heap.top(); heap.pop();
            const auto b=heap.top(); heap.pop();
            up[a.second]=up[b.second]=next;
            heap.push({a.first+b.first,next++});
        }
        const std::size_t root=next-1;
        int deepest=0;
        for (std::size_t i=0;i<n;++i) if (count[i]) {
            int d=0;
            for (std::size_t k=i;k!=root;k=up[k]) ++d;
            len[i]=std::uint8_t(std::min(d,255));
            deepest=std::max(deepest,d);
        }
        if (deepest<=most) return len;
        for (auto& c:count) if (c) c=c/2+1;   // flatter counts, shorter codes
    }
}

// Canonical codes, bits reversed for the writer.
inline std::vector<std::uint32_t> codes(const std::vector<std::uint8_t>& len) {
    std::array<std::uint32_t,17> count{}, next{};
    for (auto l:len) ++count[l];
    count[0]=0;
    for (int b=1;b<=15;++b) next[std::size_t(b+1)]=(next[std::size_t(b)]+count[std::size_t(b)])<<1;
    std::vector<std::uint32_t> out(len.size(),0);
    for (std::size_t i=0;i<len.size();++i) if (len[i]) {
        std::uint32_t c=next[len[i]]++, r=0;
        for (int k=0;k<len[i];++k) r=(r<<1)|((c>>k)&1u);
        out[i]=r;
    }
    return out;
}

inline std::string deflate(const std::vector<std::uint8_t>& in) {
    // Symbols: a byte, or 256+run for `run` more copies of the byte before (3..258).
    std::vector<std::uint16_t> symbols;
    symbols.reserve(in.size());
    for (std::size_t i=0;i<in.size();) {
        std::size_t run=0;
        if (i) while (run<258 && i+run<in.size() && in[i+run]==in[i-1]) ++run;
        if (run>=3) { symbols.push_back(std::uint16_t(256+run)); i+=run; }
        else symbols.push_back(in[i++]);
    }
    struct Length { int code, extra, value; };
    const auto lengthOf=[](int run)->Length {
        static constexpr int base[]{3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
        static constexpr int extra[]{0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
        int k=28;
        while (base[k]>run) --k;
        return {257+k,extra[k],run-base[k]};
    };
    std::vector<std::uint64_t> count(286,0);
    for (auto s:symbols) ++count[std::size_t(s<256 ? s : lengthOf(s-256).code)];
    count[256]=1;
    const auto len=lengths(count,15);
    const auto code=codes(len);
    // The table of lengths, itself Huffman coded, without its run codes.
    std::vector<std::uint64_t> used(19,0);
    for (auto l:len) ++used[l];
    ++used[1];   // the one distance code
    const auto small=lengths(used,7);
    const auto smallCode=codes(small);
    Bits b;
    b.out="\x78\x01";
    b.put(1,1); b.put(2,2);                 // last block, codes of its own
    b.put(286-257,5); b.put(0,5); b.put(19-4,4);
    for (int k:{16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15}) b.put(small[std::size_t(k)],3);
    for (auto l:len) b.put(smallCode[l],small[l]);
    b.put(smallCode[1],small[1]);
    for (auto s:symbols) {
        if (s<256) { b.put(code[s],len[s]); continue; }
        const auto l=lengthOf(s-256);
        b.put(code[std::size_t(l.code)],len[std::size_t(l.code)]);
        if (l.extra) b.put(std::uint32_t(l.value),l.extra);
        b.put(0,1);                         // distance 1
    }
    b.put(code[256],len[256]);
    b.flush();
    std::uint32_t lo=1, hi=0;
    for (auto c:in) { lo=(lo+c)%65521; hi=(hi+lo)%65521; }
    for (std::uint32_t v:{hi>>8,hi&255,lo>>8,lo&255}) b.out.push_back(char(v));
    return std::move(b.out);
}

inline std::uint32_t crc(const std::string& s) {
    static const auto table=[] {
        std::array<std::uint32_t,256> t{};
        for (std::uint32_t i=0;i<256;++i) { std::uint32_t c=i; for (int k=0;k<8;++k) c=c&1 ? 0xedb88320u^(c>>1) : c>>1; t[i]=c; }
        return t;
    }();
    std::uint32_t c=~0u;
    for (unsigned char x:s) c=table[(c^x)&255]^(c>>8);
    return ~c;
}
} // namespace detail

// `pixels`: rows from the top, `channels` (3 or 4) bytes a pixel.
inline std::string encode(int width,int height,int channels,const std::vector<std::uint8_t>& pixels) {
    if (width<1 || height<1 || (channels!=3 && channels!=4) || pixels.size()!=std::size_t(width)*std::size_t(height)*std::size_t(channels))
        throw std::invalid_argument("png: size of the picture");
    const std::size_t stride=std::size_t(width)*std::size_t(channels), step=std::size_t(channels);
    std::vector<std::uint8_t> lines, tries[4], none(stride,0);
    lines.reserve((stride+1)*std::size_t(height));
    for (auto& t:tries) t.resize(stride);
    for (int y=0;y<height;++y) {
        const std::uint8_t* row=&pixels[std::size_t(y)*stride];
        const std::uint8_t* above=y ? row-stride : none.data();
        long best=-1, least=0;
        for (std::size_t i=0;i<stride;++i) {
            const int x=row[i], a=i>=step ? row[i-step] : 0, b=above[i], c=i>=step ? above[i-step] : 0;
            const int p=a+b-c, pa=std::abs(p-a), pb=std::abs(p-b), pc=std::abs(p-c);
            tries[0][i]=std::uint8_t(x); tries[1][i]=std::uint8_t(x-a); tries[2][i]=std::uint8_t(x-b);
            tries[3][i]=std::uint8_t(x-(pa<=pb && pa<=pc ? a : pb<=pc ? b : c));
        }
        for (int k=0;k<4;++k) {
            long sum=0;
            for (auto v:tries[k]) sum+=v<128 ? v : 256-v;
            if (best<0 || sum<least) { best=k; least=sum; }
        }
        lines.push_back(std::uint8_t(best==3 ? 4 : best));
        lines.insert(lines.end(),tries[best].begin(),tries[best].end());
    }
    const auto be=[](std::uint32_t v) { std::string s; for (int k=24;k>=0;k-=8) s.push_back(char(v>>k&255)); return s; };
    std::string out("\x89PNG\r\n\x1a\n",8);
    const auto chunk=[&](const char* tag,const std::string& data) { const std::string body=std::string(tag,4)+data; out+=be(std::uint32_t(data.size()))+body+be(detail::crc(body)); };
    chunk("IHDR",be(std::uint32_t(width))+be(std::uint32_t(height))+std::string{8,char(channels==4 ? 6 : 2),0,0,0});
    chunk("IDAT",detail::deflate(lines));
    chunk("IEND","");
    return out;
}
} // namespace aiverse::genesis::png
