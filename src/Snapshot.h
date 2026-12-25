#pragma once
// Snapshot archive: one field list serves both writing and reading the full state of a
// simulation (Living.h snapshot()/restore(), Sync.h late join and rollback).
//
// A type lists its fields once in `template<class A> void io(A& a)` (or a static io(A&, T&)):
//   a(x);                 arithmetic, enum, bool, std::array / std::vector of those
//   a.list(v, fn);        vector of structs, fn(a, element) per element
//   a.map(m, fn);         (unordered_)map<uint64_t, V>, keys sorted, fn(a, value)
//   a(text);              std::string
// Out appends little-endian bytes; In reads them back and turns ok off on any mismatch
// (short input, absurd length). Floats are stored bit for bit. The bytes are only meant
// for the same build on any OS (the session ticket carries the version). Saved games use the
// same field lists with names, which are ignored here: a("name",x), see Save.h.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace aiverse::genesis::snap {

using Bytes=std::vector<std::uint8_t>;

template<class T> inline constexpr bool scalar=std::is_arithmetic_v<T> || std::is_enum_v<T>;

struct Out {
    static constexpr bool reading=false, named=false;
    Bytes b;
    bool ok=true;

    template<class T> void raw(const T& v) {
        static_assert(scalar<T>);
        if constexpr (std::is_same_v<T,bool>) { b.push_back(v ? 1 : 0); }
        else {
            using U=std::conditional_t<sizeof(T)==1,std::uint8_t,std::conditional_t<sizeof(T)==2,std::uint16_t,
                    std::conditional_t<sizeof(T)==4,std::uint32_t,std::uint64_t>>>;
            static_assert(sizeof(U)==sizeof(T));
            U u; std::memcpy(&u,&v,sizeof u);
            for (std::size_t i=0;i<sizeof u;++i) b.push_back(std::uint8_t(u>>(8*i)));
        }
    }
    void size(std::size_t n) { raw(std::uint64_t(n)); }

    template<class T> void operator()(const T& v) {
        if constexpr (scalar<T>) raw(v);
        else const_cast<T&>(v).io(*this);
    }
    template<class T,std::size_t N> void operator()(const std::array<T,N>& v) { for (const auto& x:v) (*this)(x); }
    template<class T> void operator()(const std::vector<T>& v) { size(v.size()); for (const auto& x:v) (*this)(x); }
    void operator()(const std::vector<bool>& v) { size(v.size()); for (bool x:v) raw(x); }
    void operator()(const std::string& v) { size(v.size()); for (char c:v) raw(c); }

    template<class T,class F> void list(const std::vector<T>& v,F&& fn) {
        size(v.size());
        for (const auto& x:v) fn(*this,const_cast<T&>(x));
    }
    template<class V,class F> void map(const std::unordered_map<std::uint64_t,V>& m,F&& fn) {
        std::vector<std::uint64_t> keys;
        keys.reserve(m.size());
        for (const auto& kv:m) keys.push_back(kv.first);
        std::sort(keys.begin(),keys.end());
        size(keys.size());
        for (auto k:keys) { raw(k); fn(*this,const_cast<V&>(m.at(k))); }
    }
    template<class V,class F> void map(const std::map<std::uint64_t,V>& m,F&& fn) {
        size(m.size());
        for (const auto& [k,v]:m) { raw(k); fn(*this,const_cast<V&>(v)); }
    }
    template<class T> void operator()(const char*,const T& v) { (*this)(v); }
    template<class T,class F> void list(const char*,const std::vector<T>& v,F&& fn) { list(v,fn); }
    template<class M,class F> void map(const char*,const M& m,F&& fn) { map(m,fn); }
};

struct In {
    static constexpr bool reading=true, named=false;
    const Bytes& b;
    std::size_t at=0;
    bool ok=true;

    template<class T> void raw(T& v) {
        static_assert(scalar<T>);
        if constexpr (std::is_same_v<T,bool>) {
            if (at+1>b.size()) { ok=false; v=false; return; }
            v=b[at++]!=0;
        } else {
            using U=std::conditional_t<sizeof(T)==1,std::uint8_t,std::conditional_t<sizeof(T)==2,std::uint16_t,
                    std::conditional_t<sizeof(T)==4,std::uint32_t,std::uint64_t>>>;
            if (at+sizeof(U)>b.size()) { ok=false; v=T{}; return; }
            U u=0;
            for (std::size_t i=0;i<sizeof u;++i) u|=U(U(b[at+i])<<(8*i));
            at+=sizeof u;
            std::memcpy(&v,&u,sizeof v);
        }
    }
    // A length no larger than the bytes left could hold (each element takes at least one byte).
    std::size_t size() {
        std::uint64_t n=0; raw(n);
        if (!ok || n>b.size()-at) { ok=false; return 0; }
        return std::size_t(n);
    }

    template<class T> void operator()(T& v) {
        if constexpr (scalar<T>) raw(v);
        else v.io(*this);
    }
    template<class T,std::size_t N> void operator()(std::array<T,N>& v) { for (auto& x:v) (*this)(x); }
    template<class T> void operator()(std::vector<T>& v) {
        v.assign(size(),T{});
        for (auto& x:v) { (*this)(x); if (!ok) return; }
    }
    void operator()(std::vector<bool>& v) {
        v.assign(size(),false);
        for (std::size_t i=0;i<v.size() && ok;++i) { bool x; raw(x); v[i]=x; }
    }
    void operator()(std::string& v) {
        v.assign(size(),'\0');
        for (auto& c:v) { raw(c); if (!ok) return; }
    }

    template<class T,class F> void list(std::vector<T>& v,F&& fn) {
        v.assign(size(),T{});
        for (auto& x:v) { fn(*this,x); if (!ok) return; }
    }
    template<class V,class F> void map(std::unordered_map<std::uint64_t,V>& m,F&& fn) {
        m.clear();
        const auto n=size();
        for (std::size_t i=0;i<n && ok;++i) {
            std::uint64_t k=0; raw(k);
            fn(*this,m[k]);
        }
    }
    template<class V,class F> void map(std::map<std::uint64_t,V>& m,F&& fn) {
        m.clear();
        const auto n=size();
        for (std::size_t i=0;i<n && ok;++i) {
            std::uint64_t k=0; raw(k);
            fn(*this,m[k]);
        }
    }
    template<class T> void operator()(const char*,T& v) { (*this)(v); }
    template<class T,class F> void list(const char*,std::vector<T>& v,F&& fn) { list(v,fn); }
    template<class M,class F> void map(const char*,M& m,F&& fn) { map(m,fn); }
};

} // namespace aiverse::genesis::snap
