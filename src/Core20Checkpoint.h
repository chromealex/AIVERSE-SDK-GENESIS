#pragma once
#include "Core20Types.h"
#include "engine/core/Archive.h"
#include <charconv>
#include "engine/data/Sha256.h"
#include <array>
#include <iterator>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// GPU-TWIN: exempt — bounded checkpoint I/O and cursor validation at a commit barrier.
namespace aiverse::genesis::core20::checkpoint_detail {

using Digest = std::array<std::uint8_t,32>;
inline Digest fingerprint(std::string_view bytes) {
    return data::sha256(bytes.data(), bytes.size());
}

inline void require(bool ok, const char* reason) {
    if (!ok) throw std::invalid_argument(reason);
}

inline void text(Archive& ar, std::string& value) {
    if (ar.writing()) require(value.size() <= 256, "Core20 string size");
    const auto n = ar.count(value.size());
    require(ar.ok() && n<=256 && (ar.writing() || n<=ar.remaining()), "Core20 truncated text");
    if (!ar.writing()) value.resize(n);
    ar.block(value.data(), n);
}

template<class T, class Fields>
void records(Archive& ar, std::vector<T>& values, std::size_t limit,
             std::size_t minBytes, Fields fields) {
    if (ar.writing()) require(values.size()<=limit && values.size()<=UINT32_MAX,
                              "Core20 list size");
    const auto count=ar.count(values.size(),minBytes);
    require(minBytes && ar.ok() && count<=limit &&
            (ar.writing() || count<=ar.remaining()/minBytes), "Core20 record count");
    if (!ar.writing()) values.resize(count);
    for (auto& item: values) {
        fields(ar,item);
        require(ar.ok(), "Core20 truncated record");
    }
}

inline constexpr std::uint32_t magic = 0x50433247; // G2CP
inline constexpr std::uint32_t version = 1; // core20/1, M19/1 counter-based streams

inline void validateConfig(const Config& c) {
    constexpr std::string_view variants[]={"full","no_exchange","no_recycle","no_rest",
        "no_change","reverse","flat","base","no_light","no_chemical","zero"};
    const auto& id=c.pairId;
    require(id.size()==6 && id.starts_with("v19p") && (id[4]=='0'||id[4]=='1') &&
            id[5]>='0' && id[5]<=(id[4]=='0'?'9':'5') &&
            std::find(std::begin(variants),std::end(variants),c.variant)!=std::end(variants),
            "Core20 run identity");
    require((c.solar_J==0 || (c.variant!="zero" && c.variant!="no_light")) &&
            (c.chemical_J==0 || (c.variant!="zero" && c.variant!="no_chemical" &&
             c.variant!="base")), "Core20 disabled source");
    require(c.capacity>=2 && c.capacity<=128 && c.windows>0 &&
            c.windows<=16384 && c.capacity*c.windows<=1048576 &&
            (c.step_s==450 || c.step_s==900), "Core20 horizon");
    require(c.solar_J>=0 && c.chemical_J>=0 && c.solar_J<=1000000000 && c.chemical_J<=1000000000,
            "Core20 budget");
}

inline void validate(const State& s) {
    const auto& c=s.config;
    validateConfig(c);
    require(s.index>=0 && s.index<=c.windows && s.lots.size()==std::size_t(c.capacity) &&
            s.nodes.size()<=s.lots.size(), "Core20 cursor or capacity");
    require(s.births>=0 && s.births<=c.capacity*s.index && s.deaths>=0 &&
            s.deaths<=2+s.births && 2+s.births-s.deaths==I(s.nodes.size()) &&
            s.coexist>=0 && s.coexist<=s.index && s.maxDepth>=0 &&
            s.maxDepth<=s.index && s.maxDepth<=s.births &&
            (s.maxDepth==0)==(s.births==0), "Core20 history");
    require(s.solar_J>=0 && s.solar_J<=c.solar_J && s.chemical_J>=0 &&
            s.chemical_J<=c.chemical_J && s.heat_J>=0 && s.spill_J>=0 &&
            s.spill_J<=c.solar_J-s.solar_J, "Core20 reserves");
    I energy=100+(c.solar_J-s.solar_J)+(c.chemical_J-s.chemical_J);
    require(s.heat_J<=energy && s.spill_J<=energy-s.heat_J,"Core20 heat");
    energy-=s.heat_J+s.spill_J;
    I prev=-1;
    for (const auto& n:s.nodes) {
        require(n.id>prev && n.founder>=0 && n.founder<=1 && n.depth>=0 &&
                n.depth<=s.maxDepth && n.energy_J>=0 && n.energy_J<=100 &&
                n.energy_J<=energy, "Core20 node");
        for (auto bit:{n.bits.bias,n.bits.share,n.bits.tag})
            require(bit==0 || bit==1,"Core20 trait");
        if (n.id<2) {
            require(n.parent==-1 && n.born==-1 && n.founder==n.id && n.depth==0 &&
                    !n.bits.bias && !n.bits.share && !n.bits.tag, "Core20 founder");
        } else {
            require(n.born>=0 && n.born<s.index && n.born==(n.id-2)/c.capacity &&
                    n.parent>=0 && n.parent<2+c.capacity*n.born &&
                    n.depth>=1 && n.depth<=n.born+1 &&
                    (n.parent<2 ? n.depth==1 && n.founder==n.parent : n.depth>1),
                    "Core20 lineage");
        }
        if (!s.index) require(n.energy_J==50 && !n.sleep, "Core20 opening");
        prev=n.id;
        energy-=n.energy_J;
    }
    require(!energy && (s.index || (!s.deaths && !s.heat_J && !s.spill_J &&
            s.solar_J==c.solar_J && s.chemical_J==c.chemical_J)), "Core20 balance");
    std::vector<I> owners;
    const auto run=runId(c)+"/";
    I id=0;
    for (const auto& l:s.lots) {
        require(l.id==id++, "Core20 lot order");
        const bool bound=l.pool=="bound", waste=l.pool=="waste";
        require(bound ? l.owner>=0 : ((waste || l.pool=="free") && l.owner==-1),
                "Core20 lot");
        if (bound) owners.push_back(l.owner);
        if (l.cause=="opening/m"+std::to_string(l.id)) {
            require(l.id<2 ? bound && l.owner==l.id : l.pool=="free","Core20 opening lot");
            continue;
        }
        require(l.cause.starts_with(run), "Core20 foreign lot");
        const char* end=l.cause.data()+l.cause.size();
        I index=-1,actor=-1;
        auto [p,ec]=std::from_chars(l.cause.data()+run.size(),end,index);
        require(ec==std::errc{} && index>=0 && index<s.index, "Core20 lot time");
        const std::string_view kind=waste ? "/C4/death/n" : "/C20/n";
        require(std::string_view(p,end-p).starts_with(kind),"Core20 lot operation");
        auto [last,error]=std::from_chars(p+kind.size(),end,actor);
        require(error==std::errc{} && last==end && actor>=0 && actor<2+c.capacity*index &&
                l.cause==run+std::to_string(index)+std::string(kind)+std::to_string(actor),
                "Core20 lot actor");
        if (bound) {
            const auto node=std::lower_bound(s.nodes.begin(),s.nodes.end(),l.owner,
                [](const Node& n, I owner){return n.id<owner;});
            require(node!=s.nodes.end() && node->id==l.owner && node->born==index &&
                    node->parent==actor, "Core20 lot birth");
        }
    }
    std::sort(owners.begin(),owners.end());
    require(owners.size()==s.nodes.size(), "Core20 mass");
    for (std::size_t i=0;i<owners.size();++i)
        require(owners[i]==s.nodes[i].id,"Core20 owner");
}

inline void fields(Archive& ar,State& s) {
    std::uint32_t tag=magic, schema=version, pending=0;
    ar(tag,schema,pending);
    require(ar.ok() && tag==magic && schema==version && !pending, "Core20 checkpoint header");
    auto& c=s.config;
    text(ar,c.pairId);
    text(ar,c.variant);
    ar(c.capacity,c.windows,c.step_s,c.solar_J,c.chemical_J);
    validateConfig(c);
    ar(s.index,s.solar_J,s.chemical_J,s.heat_J,s.spill_J,s.births,s.deaths,s.maxDepth,s.coexist);
    records(ar,s.nodes,c.capacity,52,[](Archive& a,Node& n) {
        a(n.id,n.parent,n.founder,n.depth,n.born,n.energy_J);
        auto sleep=std::uint8_t(n.sleep), bias=std::uint8_t(n.bits.bias);
        auto share=std::uint8_t(n.bits.share), tag=std::uint8_t(n.bits.tag);
        a(sleep,bias,share,tag);
        if (!a.writing()) {
            require(sleep<=1,"Core20 sleep");
            n.sleep=sleep!=0;
            n.bits={bias,share,tag};
        }
    });
    records(ar,s.lots,c.capacity,24,[](Archive& a,Lot& l) {
        a(l.id,l.owner);
        text(a,l.pool);
        text(a,l.cause);
    });
    require(ar.ok() && !ar.remaining(),"Core20 trailing or truncated data");
}
} // namespace aiverse::genesis::core20::checkpoint_detail

namespace aiverse::genesis::core20::checkpoint {
struct Window { I begin_s, end_s, parts; };

inline Window window(const State& s,I expectedIndex) {
    checkpoint_detail::validateConfig(s.config);
    checkpoint_detail::require(s.index==expectedIndex && s.index>=0 && s.index<s.config.windows,
                               "Core20 stale or closed window");
    return {s.index*900,(s.index+1)*900,900/s.config.step_s};
}

inline std::string save(const State& state) {
    checkpoint_detail::validate(state);
    State candidate=state; // Archive uses non-const references in both directions.
    std::string bytes;
    Archive out(&bytes);
    checkpoint_detail::fields(out,candidate);
    const auto digest=hash(bytes);
    bytes.append(reinterpret_cast<const char*>(digest.data()),digest.size());
    return bytes;
}

inline State restore(const std::string& bytes) {
    using namespace checkpoint_detail;
    constexpr auto size=Digest{}.size();
    require(bytes.size()>=size && bytes.size()<=81920,"Core20 checkpoint size");
    const auto n=bytes.size()-size;
    const auto digest=fingerprint(std::string_view(bytes.data(),n));
    require(std::equal(digest.begin(),digest.end(),
            reinterpret_cast<const unsigned char*>(bytes.data()+n)), "Core20 checksum");
    const std::string payload(bytes.data(),n);
    Archive in(payload);
    State candidate;
    fields(in,candidate);
    validate(candidate);
    return candidate;
}

inline std::string saveBarrier(const State& state,const Step* pending) {
    checkpoint_detail::require(!pending,"Core20 unfinished step");
    return save(state);
}

// The caller owns an independent commitment from its last accepted barrier.
inline State restoreChecked(const std::string& bytes,const Config& expected,I next,
                            const checkpoint_detail::Digest& trusted) {
    checkpoint_detail::require(hash(bytes)==trusted, "Core20 unexpected commitment");
    auto state=restore(bytes);
    checkpoint_detail::require(state.index==next && state.config.pairId==expected.pairId &&
        state.config.variant==expected.variant && runId(state.config)==runId(expected),
        "Core20 foreign checkpoint");
    return state;
}
} // namespace aiverse::genesis::core20::checkpoint
