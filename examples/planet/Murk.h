#pragma once
// How thick with silt the sea stands at the coasts of the Earth, measured: a year of Sentinel-2 as one picture (tools/silt/pack.py, docs/sea.md).
//
//   Murk murk; murk.open(bytes);  murk.at(lat,lon)      // 0 clear .. 1 the mouth of a great river
//
// The map of coasts knows rivers and creeks (Shore.h) but calls the channel of a port and the head of a muddy gulf open sea.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

namespace genesis::planet {

class Murk {
public:
    static constexpr int kCells=30;      // cells a degree
    /// The file: for each of 360 x 180 square degrees, from the south and from 180 W, the number of its block, two bytes, 0: all clear. Then the blocks,
    /// 30 x 30 cells of half a byte, from the south, the west one in the low bits. False: not such a file, everything stays clear.
    bool open(std::span<const std::uint8_t> file) {
        constexpr std::size_t head=360*180*2, block=kCells*kCells/2; squares_.clear(); blocks_.clear();
        if (file.size()<head || (file.size()-head)%block) return false;
        std::vector<std::uint16_t> s(360*180); const std::size_t n=(file.size()-head)/block;
        for (std::size_t i=0;i<s.size();++i) if (s[i]=std::uint16_t(file[i*2]|file[i*2+1]<<8); s[i]>n) return false;
        squares_=std::move(s); blocks_.assign(file.begin()+head,file.end()); return true;
    }
    bool empty() const { return blocks_.empty(); }
    double at(double lat, double lon) const {
        if (empty()) return 0;
        const double y=(lat+90)*kCells-.5, x=(lon+180)*kCells-.5, j=std::floor(y), i=std::floor(x), v=y-j, u=x-i;
        return (cell(int(j),int(i))*(1-u)+cell(int(j),int(i)+1)*u)*(1-v)+(cell(int(j)+1,int(i))*(1-u)+cell(int(j)+1,int(i)+1)*u)*v;
    }

private:
    double cell(int j, int i) const {
        constexpr int H=180*kCells, W=360*kCells; j=std::clamp(j,0,H-1); i=(i%W+W)%W;
        const int s=squares_[std::size_t(j/kCells*360+i/kCells)]; if (!s) return 0;
        const int at=j%kCells*kCells+i%kCells, b=blocks_[std::size_t(s-1)*(kCells*kCells/2)+std::size_t(at/2)]; return (at&1 ? b>>4 : b&15)/15.;
    }
    std::vector<std::uint16_t> squares_;
    std::vector<std::uint8_t> blocks_;
};
} // namespace genesis::planet
