#pragma once
// Saved games that outlive the SDK build that wrote them.
//
// The snapshots of Snapshot.h are bare bytes in field order, for the same build only (late join,
// rollback). A save keeps every field under its name and with its type, so a later build finds what
// it still knows, leaves the default in fields that are new, and passes over fields that are gone:
//
//   save::Writer w(info);              who wrote it, the `world` request and reply, seed, notes
//   w.add("setup",cfg);                any struct with io(): what the world is built from
//   w.add("world",sim);                living::World, realm::Realm, quest::Play or your own state
//   save::store("slot1.gsave",w.finish());
//
//   auto f=save::File::read(*save::fetch("slot1.gsave"),&why);     nullopt: not a save, or damaged
//   f->get("setup",cfg);               build the world from info().reply, cfg and info().seed ...
//   f->load("world",sim,&why);         ... and put the saved state into it; on failure sim is as before
//
// The world must be built as it was: keep the plugin's `world` reply in Info::reply rather than asking
// again, since a newer SDK may evolve other animals from the same request.
//
// Fields come from the same io()/state() lists as snapshots. A type lists `a("name",field)`,
// `a.list("name",v,fn)`, `a.map("name",m,fn)`. Rules that keep old saves readable:
//   - a renamed field keeps its old name too: a("new|old",field)
//   - a new field needs a default that is right for an old save (`T{}` in a list element)
//   - never reuse a name for another meaning; saved enums are append-only
//   - a field is written for every element or for none
// tests/Save.cpp loads the saves of older builds in tests/data/saves and fails when one of their
// fields is no longer read.
//
// File, little-endian: "GENSAVE1", u32 format, u64 body size, u64 checksum of the body (FNV-1a),
// body. The body is a tree of nodes; repeated elements are stored by column, so names are written once:
//   node    u8 name length, name, u8 kind, then by kind, for the `rows` its parent implies:
//   scalar  u8 type, rows values
//   text    rows u32 lengths, then the characters
//   group   u16 children, nodes                          (a struct inside a struct)
//   list    rows u32 counts, u16 children, nodes with sum(counts) rows
// read() checks the sum and then the whole tree before a single value is used. The sum finds damage,
// it is no protection from a forged file.
#include "Build.h"
#include "Snapshot.h"
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace aiverse::genesis::save {
using Bytes=snap::Bytes;

inline constexpr std::uint32_t kFormat=1;      // layout of the file, not of what is in it
inline constexpr char kMagic[]="GENSAVE1";     // 8 characters
inline constexpr const char* kKey="#key";      // key column of a map
inline constexpr int kMaxDepth=32, kMaxFields=4096;

enum class Kind : std::uint8_t { scalar=1, text=2, group=3, list=4 };
enum class Type : std::uint8_t { b=1, u8, i8, u16, i16, u32, i32, u64, i64, f32, f64 };
inline int width(Type t) { static constexpr int w[]={0,1,1,1,2,2,4,4,8,8,4,8}; return int(t)<=11 ? w[int(t)] : 0; }
template<class T> constexpr Type typeOf() {
    if constexpr (std::is_enum_v<T>) return typeOf<std::underlying_type_t<T>>();
    else if constexpr (std::is_same_v<T,bool>) return Type::b;
    else if constexpr (std::is_floating_point_v<T>) { static_assert(sizeof(T)<=8); return sizeof(T)==4 ? Type::f32 : Type::f64; }
    else {
        constexpr bool s=std::is_signed_v<T>;
        return sizeof(T)==1 ? (s ? Type::i8 : Type::u8) : sizeof(T)==2 ? (s ? Type::i16 : Type::u16)
             : sizeof(T)==4 ? (s ? Type::i32 : Type::u32) : (s ? Type::i64 : Type::u64);
    }
}

struct Node {
    std::string name;
    Kind kind=Kind::group;
    Type type=Type::u8;
    std::uint64_t rows=0;
    std::vector<std::uint32_t> counts;            // text: lengths, list: elements, per row
    Bytes data;                                   // scalar values or characters
    std::vector<std::unique_ptr<Node>> children;
    // reading and writing positions
    std::size_t hint=0;                           // child after the one found last
    std::uint64_t row=0, at=0;
    bool used=false;
};

namespace detail {
inline std::uint64_t sum(const std::uint8_t* p,std::size_t n) {
    std::uint64_t h=1469598103934665603ULL;
    for (std::size_t i=0;i<n;++i) { h^=p[i]; h*=1099511628211ULL; }
    return h;
}
template<class U> void put(Bytes& b,U v) { for (std::size_t i=0;i<sizeof v;++i) b.push_back(std::uint8_t(std::uint64_t(v)>>(8*i))); }
template<class U> U take(const std::uint8_t* p) { std::uint64_t v=0; for (std::size_t i=0;i<sizeof(U);++i) v|=std::uint64_t(p[i])<<(8*i); return U(v); }
template<class T> void putValue(Bytes& b,T v) {
    if constexpr (std::is_enum_v<T>) putValue(b,std::underlying_type_t<T>(v));
    else if constexpr (std::is_same_v<T,float>) { std::uint32_t u; std::memcpy(&u,&v,4); put(b,u); }
    else if constexpr (std::is_same_v<T,double>) { std::uint64_t u; std::memcpy(&u,&v,8); put(b,u); }
    else for (std::size_t i=0;i<sizeof v;++i) b.push_back(std::uint8_t(std::uint64_t(v)>>(8*i)));
}
// The next name of an "a|b|c" list.
inline std::string_view word(std::string_view& names) {
    const auto bar=names.find('|');
    const auto w=names.substr(0,bar);
    names=bar==std::string_view::npos ? std::string_view{} : names.substr(bar+1);
    return w;
}
inline Node* child(Node& n,std::string_view name) {
    if (n.hint<n.children.size() && n.children[n.hint]->name==name) return n.children[n.hint++].get();
    for (std::size_t i=0;i<n.children.size();++i) if (n.children[i]->name==name) { n.hint=i+1; return n.children[i].get(); }
    return nullptr;
}
template<class T> struct isVector : std::false_type {};
template<class T> struct isVector<std::vector<T>> : std::true_type {};
template<class T> struct isArray : std::false_type {};
template<class T,std::size_t N> struct isArray<std::array<T,N>> : std::true_type {};
} // namespace detail

// ---------------------------------------------------------------- archives

// Writes named fields into a tree.
class Out {
public:
    static constexpr bool reading=false, named=true;
    explicit Out(Node& root) : at_(&root) { ++root.rows; }

    template<class T> void operator()(const char* names,const T& v) {
        std::string_view all=names;
        value(detail::word(all),v);
    }
    template<class T,class F> void list(const char* names,const std::vector<T>& v,F&& fn) {
        std::string_view all=names;
        Node* const up=at_;
        Node& n=open(detail::word(all),Kind::list);
        n.counts.push_back(std::uint32_t(v.size()));
        at_=&n;
        for (const auto& x:v) { n.hint=0; fn(*this,const_cast<T&>(x)); }
        at_=up;
    }
    template<class V,class F> void map(const char* names,const std::unordered_map<std::uint64_t,V>& m,F&& fn) {
        std::vector<std::uint64_t> keys;
        keys.reserve(m.size());
        for (const auto& kv:m) keys.push_back(kv.first);
        std::sort(keys.begin(),keys.end());
        list(names,keys,[&](Out& a,std::uint64_t& k) { a(kKey,k); fn(a,const_cast<V&>(m.at(k))); });
    }
    template<class V,class F> void map(const char* names,const std::map<std::uint64_t,V>& m,F&& fn) {
        std::vector<std::uint64_t> keys;
        for (const auto& kv:m) keys.push_back(kv.first);
        list(names,keys,[&](Out& a,std::uint64_t& k) { a(kKey,k); fn(a,const_cast<V&>(m.at(k))); });
    }
    void fail(const std::string& m) { throw std::logic_error("save: "+m); }

private:
    Node& open(std::string_view name,Kind kind) {
        Node* n=detail::child(*at_,name);
        if (!n) {
            at_->children.push_back(std::make_unique<Node>());
            n=at_->children.back().get();
            n->name=name; n->kind=kind;
            at_->hint=at_->children.size();
        }
        if (n->kind!=kind) fail("field "+n->name+" has two kinds");
        ++n->rows;
        return *n;
    }
    template<class T> void value(std::string_view name,const T& v) {
        if constexpr (snap::scalar<T>) {
            Node& n=open(name,Kind::scalar);
            if (n.rows==1) n.type=typeOf<T>();
            else if (n.type!=typeOf<T>()) fail("field "+n.name+" has two types");
            detail::putValue(n.data,v);
        } else if constexpr (std::is_same_v<T,std::string>) {
            Node& n=open(name,Kind::text);
            n.counts.push_back(std::uint32_t(v.size()));
            n.data.insert(n.data.end(),v.begin(),v.end());
        } else if constexpr (detail::isVector<T>::value || detail::isArray<T>::value) {
            Node* const up=at_;
            Node& n=open(name,Kind::list);
            n.counts.push_back(std::uint32_t(v.size()));
            at_=&n;
            for (std::size_t i=0;i<v.size();++i) {
                n.hint=0;
                if constexpr (std::is_same_v<T,std::vector<bool>>) value("",bool(v[i]));
                else value("",v[i]);
            }
            at_=up;
        } else {
            Node* const up=at_;
            Node& n=open(name,Kind::group);
            n.hint=0;
            at_=&n;
            const_cast<T&>(v).io(*this);
            at_=up;
        }
    }
    Node* at_;
};

// Reads named fields out of a checked tree. A field the save does not have keeps its value and is
// listed in missing(); one of another kind, or a number that does not fit, fails with a reason.
class In {
public:
    static constexpr bool reading=true, named=true;
    bool ok=true;
    explicit In(Node& root) : at_(&root) { root.hint=0; }

    template<class T> void operator()(const char* names,T& v) {
        if (!ok) return;
        if (Node* n=find(names)) value(*n,v);
    }
    template<class T,class F> void list(const char* names,std::vector<T>& v,F&& fn) {
        if (!ok) return;
        Node* n=find(names);
        if (!n || !is(*n,Kind::list)) return;
        v.assign(n->counts[std::size_t(n->row++)],T{});
        Node* const up=at_;
        at_=n;
        for (auto& x:v) { n->hint=0; fn(*this,x); if (!ok) break; }
        at_=up;
    }
    template<class V,class F> void map(const char* names,std::unordered_map<std::uint64_t,V>& m,F&& fn) { mapped(names,m,fn); }
    template<class V,class F> void map(const char* names,std::map<std::uint64_t,V>& m,F&& fn) { mapped(names,m,fn); }

    void fail(const std::string& m) { if (ok) why_=m; ok=false; }
    const std::string& why() const { return why_; }
    const std::vector<std::string>& missing() const { return missing_; }

private:
    template<class M,class F> void mapped(const char* names,M& m,F&& fn) {
        if (!ok) return;
        Node* n=find(names);
        if (!n || !is(*n,Kind::list)) return;
        m.clear();
        const auto count=n->counts[std::size_t(n->row++)];
        Node* const up=at_;
        at_=n;
        for (std::uint32_t i=0;i<count && ok;++i) {
            n->hint=0;
            std::uint64_t k=0;
            (*this)(kKey,k);
            fn(*this,m[k]);
        }
        at_=up;
    }
    Node* find(const char* names) {
        std::string_view all=names;
        const auto first=all;
        do if (Node* n=detail::child(*at_,detail::word(all))) { n->used=true; return n; }
        while (!all.empty());
        std::string_view f=first;
        const auto name=at_->name+"."+std::string(detail::word(f));
        if (std::find(missing_.begin(),missing_.end(),name)==missing_.end()) missing_.push_back(name);
        return nullptr;
    }
    bool is(const Node& n,Kind k) {
        if (n.kind!=k) fail("field "+n.name+" is of another kind in this save");
        return ok;
    }
    // Step over a node's next `rows` rows (array elements this build has no place for).
    void skip(Node& n,std::uint64_t rows) {
        if (n.kind==Kind::text) for (std::uint64_t i=0;i<rows;++i) n.at+=n.counts[std::size_t(n.row+i)];
        std::uint64_t inner=rows;
        if (n.kind==Kind::list) { inner=0; for (std::uint64_t i=0;i<rows;++i) inner+=n.counts[std::size_t(n.row+i)]; }
        n.row+=rows;
        for (auto& c:n.children) skip(*c,inner);
    }
    template<class T,class S> void convert(const Node& n,S s,T& v) {
        if constexpr (std::is_enum_v<T>) { std::underlying_type_t<T> u{}; convert(n,s,u); v=T(u); }
        else if constexpr (std::is_same_v<T,S>) v=s;
        else if constexpr (std::is_same_v<T,bool>) v=s!=S(0);
        else if constexpr (std::is_same_v<S,bool>) v=T(s ? 1 : 0);
        else if constexpr (std::is_floating_point_v<T>) v=T(s);
        else if constexpr (std::is_floating_point_v<S>) {
            // 2^63 is exact in double; anything past the target's range or NaN is refused.
            const double r=std::nearbyint(double(s));
            const double lo=double(std::numeric_limits<T>::min()), hi=std::ldexp(1.0,std::numeric_limits<T>::digits);
            if (!(r>=lo && r<hi)) { fail("field "+n.name+" does not fit"); return; }
            v=T(r);
        } else {
            if (!std::in_range<T>(s)) { fail("field "+n.name+" does not fit"); return; }
            v=T(s);
        }
    }
    template<class T> void scalar(Node& n,T& v) {
        const std::uint8_t* p=n.data.data()+std::size_t(n.row)*std::size_t(width(n.type));
        ++n.row;
        const auto bits32=[&]{ float f; const auto u=detail::take<std::uint32_t>(p); std::memcpy(&f,&u,4); return f; };
        const auto bits64=[&]{ double f; const auto u=detail::take<std::uint64_t>(p); std::memcpy(&f,&u,8); return f; };
        switch (n.type) {
            case Type::b: convert(n,p[0]!=0,v); break;
            case Type::u8: convert(n,detail::take<std::uint8_t>(p),v); break;
            case Type::i8: convert(n,detail::take<std::int8_t>(p),v); break;
            case Type::u16: convert(n,detail::take<std::uint16_t>(p),v); break;
            case Type::i16: convert(n,detail::take<std::int16_t>(p),v); break;
            case Type::u32: convert(n,detail::take<std::uint32_t>(p),v); break;
            case Type::i32: convert(n,detail::take<std::int32_t>(p),v); break;
            case Type::u64: convert(n,detail::take<std::uint64_t>(p),v); break;
            case Type::i64: convert(n,detail::take<std::int64_t>(p),v); break;
            case Type::f32: convert(n,bits32(),v); break;
            case Type::f64: convert(n,bits64(),v); break;
        }
    }
    template<class T> void value(Node& n,T& v) {
        if constexpr (snap::scalar<T>) { if (is(n,Kind::scalar)) scalar(n,v); }
        else if constexpr (std::is_same_v<T,std::string>) {
            if (!is(n,Kind::text)) return;
            const auto len=n.counts[std::size_t(n.row++)];
            v.assign(reinterpret_cast<const char*>(n.data.data())+n.at,len);
            n.at+=len;
        } else if constexpr (detail::isVector<T>::value || detail::isArray<T>::value) {
            if (!is(n,Kind::list)) return;
            const std::size_t count=n.counts[std::size_t(n.row++)];
            if constexpr (detail::isVector<T>::value) v.assign(count,typename T::value_type{});
            Node* c=count>0 ? detail::child(n,"") : nullptr;
            if (count>0 && !c) { fail("list "+n.name+" has no elements"); return; }
            if (c) c->used=true;
            const std::size_t fits=std::min<std::size_t>(count,v.size());
            for (std::size_t i=0;i<fits && ok;++i) {
                if constexpr (std::is_same_v<T,std::vector<bool>>) { bool x=false; value(*c,x); v[i]=x; }
                else value(*c,v[i]);
            }
            if (ok && fits<count) skip(*c,count-fits);
        } else {
            if (!is(n,Kind::group)) return;
            Node* const up=at_;
            n.hint=0;
            at_=&n;
            v.io(*this);
            at_=up;
        }
    }
    Node* at_;
    std::string why_;
    std::vector<std::string> missing_;
};

// ---------------------------------------------------------------- file

// What a save says about itself. `game` is for the game's own notes (slot name, place, time).
struct Info {
    std::string build=save::build();   // the build that wrote it (Build.h)
    std::uint32_t numeric=0;           // AIVERSE_NUMERIC_FLOAT of that build; either mode loads the other's saves
    std::string world;                 // request of the `world` method (JSON)
    std::string reply;                 // its reply: the planet's species as they were (kit::read)
    std::uint64_t seed=1;              // living world seed
    std::map<std::string,std::string> game;

    template<class A> void io(A& a) {
        a("build",build); a("numeric",numeric); a("world",world); a("reply",reply); a("seed",seed);
        std::vector<std::string> k, v;
        if constexpr (!A::reading) for (const auto& [x,y]:game) { k.push_back(x); v.push_back(y); }
        a("gameKeys",k); a("gameValues",v);
        if constexpr (A::reading) { game.clear(); for (std::size_t i=0;i<k.size() && i<v.size();++i) game[k[i]]=v[i]; }
    }
};

class Writer {
public:
    explicit Writer(const Info& info) { add("info",info); }
    // Any struct with io(), a scalar, string or vector. A simulation also keeps its digest.
    template<class T> void add(const char* name,const T& v) {
        for (const auto& c:root_.children) if (c->name==name) throw std::logic_error(std::string("save: two sections ")+name);
        root_.hint=root_.rows=0;
        Out a(root_);
        a(name,v);
        if constexpr (requires { v.digest(); }) a((std::string(name)+"#digest").c_str(),std::uint64_t(v.digest()));
    }
    Bytes finish() const {
        Bytes body;
        write(body,root_,0);
        Bytes out(kMagic,kMagic+8);
        detail::put(out,kFormat);
        detail::put(out,std::uint64_t(body.size()));
        detail::put(out,detail::sum(body.data(),body.size()));
        out.insert(out.end(),body.begin(),body.end());
        return out;
    }

private:
    static void write(Bytes& b,const Node& n,int depth) {
        if (n.name.size()>255 || n.children.size()>std::size_t(kMaxFields) || depth>kMaxDepth) throw std::logic_error("save: field "+n.name+" is too long, wide or deep");
        b.push_back(std::uint8_t(n.name.size()));
        b.insert(b.end(),n.name.begin(),n.name.end());
        b.push_back(std::uint8_t(n.kind));
        if (n.kind==Kind::scalar) b.push_back(std::uint8_t(n.type));
        for (auto c:n.counts) detail::put(b,c);
        b.insert(b.end(),n.data.begin(),n.data.end());
        if (n.kind!=Kind::group && n.kind!=Kind::list) return;
        std::uint64_t rows=n.rows;
        if (n.kind==Kind::list) { rows=0; for (auto c:n.counts) rows+=c; }
        detail::put(b,std::uint16_t(n.children.size()));
        for (const auto& c:n.children) {
            // Columns only line up when a field is written for every element.
            if (c->rows!=rows) throw std::logic_error("save: field "+n.name+"."+c->name+" is written for "+std::to_string(c->rows)+" of "+std::to_string(rows)+" elements");
            write(b,*c,depth+1);
        }
    }
    Node root_;
};

class File {
public:
    // Checks the header, the sum and the whole structure. Nullopt with a reason a player can be shown.
    static std::optional<File> read(const Bytes& b,std::string* why=nullptr) {
        const auto no=[&](std::string m)->std::optional<File> { if (why) *why=std::move(m); return std::nullopt; };
        if (b.size()<28 || std::memcmp(b.data(),kMagic,8)!=0) return no("not a GENESIS save");
        const auto format=detail::take<std::uint32_t>(b.data()+8);
        if (format!=kFormat) return no("save format "+std::to_string(format)+", this SDK reads "+std::to_string(kFormat)+(format>kFormat ? ": update the game" : ""));
        if (detail::take<std::uint64_t>(b.data()+12)!=b.size()-28) return no("the save is cut short or has extra bytes");
        if (detail::take<std::uint64_t>(b.data()+20)!=detail::sum(b.data()+28,b.size()-28)) return no("the save is damaged (checksum)");
        File f;
        std::size_t at=28;
        f.root_=std::make_unique<Node>();
        if (!parse(b,at,*f.root_,1,0) || at!=b.size() || f.root_->kind!=Kind::group) return no("the save is damaged (structure)");
        std::string w;
        if (!f.get("info",f.info_,&w)) return no("the save has no readable header: "+w);
        return f;
    }

    const Info& info() const { return info_; }
    // Written by another build of the SDK than this one (or by one that cannot be told apart).
    bool foreign() const { return info_.build!=save::build() || !stamped(); }
    bool has(const char* name) const { for (const auto& c:root_->children) if (c->name==name) return true; return false; }

    // Read a section into a value; it is unchanged on failure.
    template<class T> bool get(const char* name,T& out,std::string* why=nullptr) {
        T v=out;
        if (!section(name,v,why)) return false;
        out=std::move(v);
        return true;
    }
    // Read a section into a simulation built the way the saved one was: World, Realm, quest::Play
    // (io, settle, digest, snapshot, restore). On failure it is put back as it was.
    template<class Sim> bool load(const char* name,Sim&& sim,std::string* why=nullptr) {
        const auto before=sim.snapshot();
        std::string w;
        bool good=section(name,sim,&w);
        if (good && !sim.settle()) { good=false; w="the saved state is not consistent"; }
        // The same build must arrive at the very same state. Another one may count its digest differently.
        std::uint64_t digest=0;
        if (good && !foreign() && has((std::string(name)+"#digest").c_str()) &&
            section((std::string(name)+"#digest").c_str(),digest,nullptr,false) && digest!=sim.digest()) { good=false; w="the restored world differs from the saved one: it was built another way"; }
        if (good) return true;
        sim.restore(before);
        if (why) *why=std::string(name)+": "+w;
        return false;
    }

    // Of the last section read: fields this build has and the save does not (defaults were kept),
    // and fields of the save this build no longer reads.
    const std::vector<std::string>& missing() const { return missing_; }
    const std::vector<std::string>& lost() const { return lost_; }

private:
    template<class T> bool section(const char* name,T& v,std::string* why,bool report=true) {
        for (auto& c:root_->children) if (c->name==name) rewind(*c);
        In a(*root_);
        a(name,v);
        if (!has(name)) a.fail(std::string("no section ")+name);
        if (report) {
            missing_=a.missing();
            lost_.clear();
            for (auto& c:root_->children) if (c->name==name) unread(*c,c->name,lost_);
        }
        if (!a.ok && why) *why=a.why();
        return a.ok;
    }
    static void rewind(Node& n) { n.row=n.at=0; n.hint=0; n.used=false; for (auto& c:n.children) rewind(*c); }
    static void unread(const Node& n,const std::string& path,std::vector<std::string>& out) {
        if (!n.used) { out.push_back(path); return; }
        for (const auto& c:n.children) if (c->rows>0) unread(*c,path+"."+c->name,out);
    }
    static bool parse(const Bytes& b,std::size_t& at,Node& n,std::uint64_t rows,int depth) {
        const auto left=[&]{ return std::uint64_t(b.size()-at); };
        if (depth>kMaxDepth || left()<1) return false;
        const std::size_t len=b[at++];
        if (left()<len+1) return false;
        n.name.assign(reinterpret_cast<const char*>(b.data())+at,len);
        at+=len;
        n.kind=Kind(b[at++]);
        n.rows=rows;
        if (n.kind==Kind::scalar) {
            if (left()<1) return false;
            n.type=Type(b[at++]);
            const auto w=std::uint64_t(width(n.type));
            if (w==0 || rows>left()/w) return false;
            n.data.assign(b.begin()+std::ptrdiff_t(at),b.begin()+std::ptrdiff_t(at+rows*w));
            at+=std::size_t(rows*w);
            return true;
        }
        std::uint64_t total=rows;
        if (n.kind==Kind::text || n.kind==Kind::list) {
            if (rows>left()/4) return false;
            n.counts.resize(std::size_t(rows));
            total=0;
            for (auto& c:n.counts) { c=detail::take<std::uint32_t>(b.data()+at); at+=4; total+=c; }
            // Every element takes at least a byte, so a made-up count cannot ask for memory.
            if (total>left()) return false;
        }
        if (n.kind==Kind::text) {
            n.data.assign(b.begin()+std::ptrdiff_t(at),b.begin()+std::ptrdiff_t(at+total));
            at+=std::size_t(total);
            return true;
        }
        if ((n.kind!=Kind::group && n.kind!=Kind::list) || left()<2) return false;
        const auto children=detail::take<std::uint16_t>(b.data()+at);
        at+=2;
        if (children>kMaxFields || (n.kind==Kind::list && total>0 && children==0)) return false;
        for (int i=0;i<children;++i) {
            n.children.push_back(std::make_unique<Node>());
            Node& c=*n.children.back();
            if (!parse(b,at,c,total,depth+1)) return false;
            for (int j=0;j<i;++j) if (n.children[std::size_t(j)]->name==c.name) return false;
        }
        return true;
    }

    std::unique_ptr<Node> root_;
    Info info_;
    std::vector<std::string> missing_, lost_;
};

// ---------------------------------------------------------------- disk

// Writes beside the target and renames over it, so a crash or a full disk leaves the old save whole.
inline bool store(const std::filesystem::path& path,const Bytes& b,std::string* why=nullptr) {
    auto part=path;
    part+=".part";
    std::FILE* f=
#ifdef _WIN32
        _wfopen(part.c_str(),L"wb");
#else
        std::fopen(part.c_str(),"wb");
#endif
    bool good=f!=nullptr;
    if (f) {
        good=std::fwrite(b.data(),1,b.size(),f)==b.size();
        good=std::fflush(f)==0 && good;
        good=std::fclose(f)==0 && good;
    }
    std::error_code e;
    if (good) std::filesystem::rename(part,path,e);
    if (good && !e) return true;
    if (why) *why="cannot write "+path.string()+(e ? ": "+e.message() : "");
    std::filesystem::remove(part,e);
    return false;
}
inline std::optional<Bytes> fetch(const std::filesystem::path& path) {
    std::FILE* f=
#ifdef _WIN32
        _wfopen(path.c_str(),L"rb");
#else
        std::fopen(path.c_str(),"rb");
#endif
    if (!f) return std::nullopt;
    Bytes b;
    std::uint8_t chunk[65536];
    for (std::size_t n;(n=std::fread(chunk,1,sizeof chunk,f))>0;) b.insert(b.end(),chunk,chunk+n);
    const bool good=std::ferror(f)==0;
    std::fclose(f);
    if (!good) return std::nullopt;
    return b;
}

} // namespace aiverse::genesis::save
