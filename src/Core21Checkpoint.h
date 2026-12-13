#pragma once
#include "Core21Types.h"
#include <bit>
#include <string_view>

// GPU-TWIN: exempt — bounded checkpoint I/O at the ECS commit barrier.
namespace aiverse::genesis::core21::checkpoint {
using Digest = std::array<std::uint8_t,32>;
namespace detail {
inline void need(bool ok) {
    if (!ok) throw std::invalid_argument("Core21 invalid checkpoint");
}
inline void config(const Config& c) {
    const auto& id=c.pairId;
    need(id.size()==6 && id.starts_with("v19p") && (id[4]=='0' || id[4]=='4') && id[5]>='0' && id[5]<='3');
    const auto& v=c.variant;
    need(v=="baseline" || v=="metabolism" || v=="competition" || v=="reproduction" ||
         v=="lifecycle" || v=="environment" || v=="joint");
    need(c.capacity>=2 && c.capacity<=16 && c.windows>=1 && c.windows<=16384 &&
         (c.step_s==450 || c.step_s==900) && c.solar_J>=0 && c.solar_J<=655360 &&
         c.chemical_J>=0 && c.chemical_J<=960 && c.solar_J%10==0 && c.chemical_J%10==0);
}
inline void validate(const State& s) {
    const auto& c=s.config;
    config(c);
    need(s.index>=0 && s.index<=c.windows && s.lots.size()==std::size_t(c.capacity) &&
         s.life.size()==s.nodes.size() && s.nodes.size()<=s.lots.size());
    need(s.births>=0 && s.births<=c.capacity*s.index && s.deaths>=0 &&
         s.deaths==2+s.births-I(s.nodes.size()) && s.coexist>=0 && s.coexist<=s.index &&
         s.maxDepth>=0 && s.maxDepth<=s.index && s.maxDepth<=s.births &&
         (s.maxDepth==0)==(s.births==0));
    need(s.solar_J>=0 && s.solar_J<=c.solar_J && s.chemical_J>=0 && s.chemical_J<=c.chemical_J &&
         s.solar_J%10==0 && s.chemical_J%10==0 && s.spill_J>=0 &&
         s.spill_J<=c.solar_J-s.solar_J && s.spill_J%10==0 && s.heat_J>=0);
    I balance=100+c.solar_J+c.chemical_J-s.solar_J-s.chemical_J-s.spill_J;
    need(s.heat_J<=balance);
    balance-=s.heat_J;
    if (!s.index) need(s.nodes.size()==2 && !s.heat_J && !s.spill_J &&
                       s.solar_J==c.solar_J && s.chemical_J==c.chemical_J);
    std::vector<I> owners;
    for (I j=0;j<c.capacity;++j) {
        const auto& l=s.lots[j];
        need(l.id==j && !l.cause.empty() && l.cause.size()<=256);
        if (l.pool=="bound") {
            need(l.owner>=0);
            owners.push_back(l.owner);
        } else need((l.pool=="waste" || l.pool=="free") && l.owner==-1);
        if (!s.index) need(j<2 ? l.owner==j : l.pool=="free");
    }
    std::sort(owners.begin(),owners.end());
    need(owners.size()==s.nodes.size());
    I prev=-1;
    for (std::size_t j=0;j<s.nodes.size();++j) {
        const auto& n=s.nodes[j];
        const auto& life=s.life[j];
        need(n.id>prev && n.id==owners[j] && life.id==n.id && n.energy_J>=0 &&
             n.energy_J<=100 && n.founder>=0 && n.founder<=1 &&
             n.depth>=0 && n.depth<=s.maxDepth && life.damage>=0 && life.damage<=100 &&
             (life.patch==0 || life.patch==1));
        for (int bit:{n.bits.bias,n.bits.share,n.bits.tag}) need(bit==0 || bit==1);
        if (n.id<2) need(n.parent==-1 && n.born==-1 && n.depth==0 && n.founder==n.id);
        else need(n.born>=0 && n.born<s.index && (n.id-2)/c.capacity==n.born &&
                  n.parent>=0 && n.parent<2+c.capacity*n.born && n.depth<=n.born+1 &&
                  (n.parent<2 ? n.depth==1 && n.founder==n.parent : n.depth>1));
        need(life.age==s.index-1-n.born);
        if (!s.index) need(n.energy_J==50 && !n.sleep && !n.bits.bias && !n.bits.share &&
                           !n.bits.tag && !life.damage && life.patch==n.id%2);
        balance-=n.energy_J;
        prev=n.id;
    }
    need(balance==0);
}

// Canonical fixed-width little-endian integers, length-delimited strings.
// A single field list serves both directions. No raw struct padding.
struct Writer {
    std::string bytes="G21CP1";
    void field(I& n) {
        auto x=std::bit_cast<std::uint64_t>(n);
        for (int i=0;i<8;++i,x>>=8) bytes.push_back(char(x&255));
    }
    void field(std::string& s) { I n=I(s.size()); field(n); bytes+=s; }
    template<class T> void bit(T& x) { bytes.push_back(char(x)); }
    template<class T> void size(std::vector<T>& v) { I n=I(v.size()); field(n); }
};
struct Reader {
    std::string_view bytes;
    void field(I& n) {
        need(bytes.size()>=8);
        std::uint64_t x=0;
        for (int i=0;i<8;++i) x|=std::uint64_t(std::uint8_t(bytes[i]))<<(8*i);
        bytes.remove_prefix(8);
        n=std::bit_cast<I>(x);
    }
    void field(std::string& s) {
        I n;
        field(n);
        need(n>=0 && n<=256 && std::size_t(n)<=bytes.size());
        s.assign(bytes.substr(0,n));
        bytes.remove_prefix(n);
    }
    template<class T> void bit(T& x) {
        need(!bytes.empty() && (bytes[0]==0 || bytes[0]==1));
        x=bytes[0];
        bytes.remove_prefix(1);
    }
    template<class T> void size(std::vector<T>& v) {
        I n;
        field(n);
        need(n>=0 && n<=16);
        v.resize(n);
    }
};
template<class Codec> inline void fields(Codec& a, State& s) {
    auto io=[&](auto&... x){ (a.field(x),...); };
    auto& c=s.config;
    io(c.pairId,c.variant,c.capacity,c.windows,c.step_s,c.solar_J,c.chemical_J);
    io(s.index,s.solar_J,s.chemical_J,s.heat_J,s.spill_J,s.births,s.deaths,s.maxDepth,s.coexist);
    a.size(s.nodes);
    for (auto& n:s.nodes) {
        io(n.id,n.parent,n.founder,n.depth,n.born,n.energy_J);
        a.bit(n.sleep); a.bit(n.bits.bias); a.bit(n.bits.share); a.bit(n.bits.tag);
    }
    a.size(s.life);
    for (auto& l:s.life) io(l.id,l.age,l.damage,l.patch);
    a.size(s.lots);
    for (auto& l:s.lots) io(l.id,l.owner,l.pool,l.cause);
}
} // namespace detail

inline std::string save(const State& s) {
    detail::validate(s);
    detail::Writer writer;
    State scratch=s;
    detail::fields(writer,scratch);
    const auto digest=core20::hash(writer.bytes);
    writer.bytes.append(reinterpret_cast<const char*>(digest.data()),digest.size());
    return std::move(writer.bytes);
}
inline State restore(const std::string& bytes,const Config& expected,I index) {
    using detail::need;
    detail::config(expected);
    need(bytes.size()>=38 && bytes.size()<=8192 && bytes.starts_with("G21CP1"));
    const auto n=bytes.size()-32;
    const auto h=core20::hash(bytes.substr(0,n));
    need(std::equal(h.begin(),h.end(),reinterpret_cast<const unsigned char*>(bytes.data()+n)));
    detail::Reader reader{std::string_view(bytes).substr(6,n-6)};
    State s;
    detail::fields(reader,s);
    const auto& c=s.config;
    need(reader.bytes.empty() && s.index==index && c.pairId==expected.pairId &&
         c.variant==expected.variant && c.windows==expected.windows && c.capacity==expected.capacity &&
         c.step_s==expected.step_s && c.solar_J==expected.solar_J && c.chemical_J==expected.chemical_J);
    detail::validate(s);
    return s;
}
inline State restoreChecked(const std::string& bytes,const Config& expected,I index,
                            const Digest& trusted) {
    detail::need(bytes.size()<=8192 && core20::hash(bytes)==trusted);
    return restore(bytes,expected,index);
}
} // namespace aiverse::genesis::core21::checkpoint
