#include "Gait.h"
#include "engine/platform/PluginJson.h"
#include <charconv>
#include <cmath>
#include <map>
#include <stdexcept>

namespace aiverse::genesis::gait {
namespace {
using plugins::json::Value;

[[noreturn]] void fail(const std::string& message) {throw std::invalid_argument("gait: "+message);}

int64_t integer(const Value& v,const std::string& field,int64_t lo,int64_t hi) {
    int64_t n=0;
    const char* end=v.s.data()+v.s.size();
    auto parsed=std::from_chars(v.s.data(),end,n);
    if (v.type!=Value::Type::Number || parsed.ec!=std::errc{} || parsed.ptr!=end)
        fail(field+" must be an integer");
    if (n<lo || n>hi) fail(field+" must be "+std::to_string(lo)+".."+std::to_string(hi));
    return n;
}

const std::string& text(const Value& v,const std::string& field) {
    if (v.type!=Value::Type::String) fail(field+" must be a string");
    return v.s;
}

void unique(const Value& obj,const std::string& where) {
    for (const auto& [key,v] : obj.obj)
        if (obj.find(key)!=&v) fail("duplicate key "+key+" in "+where);
}

Value rotations(const Clip& clip,const Rig& rig) {
    auto out=Value::object();
    for (const auto& [bone,keys] : clip.rotations) {
        auto list=Value::array();
        for (const auto& q : keys) {
            auto row=Value::array();
            for (auto c : q) row.push(Value::number(c));
            list.push(std::move(row));
        }
        out.set(rig.bones[bone].name,std::move(list));
    }
    return out;
}

Value translations(const Clip& clip,const Rig& rig) {
    auto out=Value::object();
    for (const auto& [bone,keys] : clip.translations) {
        auto list=Value::array();
        for (const auto& t : keys) {
            auto row=Value::array();
            for (auto c : t) row.push(Value::number(c));
            list.push(std::move(row));
        }
        out.set(rig.bones[bone].name,std::move(list));
    }
    return out;
}
} // namespace

std::string reply(const std::string& args) {
    if (args.size()>256*1024) fail("request exceeds 256 KiB");
    Value obj;
    std::string error;
    if (!plugins::json::parse(args,obj,&error)) fail("malformed JSON"+(error.empty() ? "" : ": "+error));
    if (!obj.isObject()) fail("expected a JSON object");
    unique(obj,"request");
    for (const auto& [key,v] : obj.obj)
        if (key!="gravityMilliG" && key!="bones" && key!="legs" && key!="body" && key!="head" &&
            key!="tail" && key!="frames" && key!="froudePermille" && key!="gaits" && key!="massGrams" && key!="actions")
            fail("unknown key "+key);

    Rig rig;
    Options options;
    int64_t gravity=1000, froude=250;
    if (auto v=obj.find("gravityMilliG")) gravity=integer(*v,"gravityMilliG",50,20000);
    if (auto v=obj.find("froudePermille")) froude=integer(*v,"froudePermille",50,1000);
    if (auto v=obj.find("frames")) options.frames=int(integer(*v,"frames",16,240));
    if (auto v=obj.find("gaits")) {
        if (v->type!=Value::Type::Bool) fail("gaits must be true or false");
        options.gaits=v->b;
    }
    if (auto v=obj.find("actions")) {
        if (v->type!=Value::Type::Bool) fail("actions must be true or false");
        options.actions=v->b;
    }
    if (auto v=obj.find("massGrams")) options.massKg=integer(*v,"massGrams",1,1000000000)*1e-3;
    options.gravity=gravity/1000.;
    options.froude=froude/1000.;

    const Value* bones=obj.find("bones");
    if (!bones || !bones->isArray()) fail("bones must be an array");
    if (bones->arr.size()<2 || bones->arr.size()>512) fail("bones must list 2..512 bones");
    std::map<std::string,int> index;
    for (const auto& b : bones->arr) {
        if (!b.isObject()) fail("each bone must be an object");
        const std::string where="bone "+std::to_string(rig.bones.size());
        unique(b,where);
        for (const auto& [key,v] : b.obj)
            if (key!="name" && key!="parent" && key!="positionUm") fail("unknown key "+key+" in "+where);
        const Value* name=b.find("name");
        const Value* parent=b.find("parent");
        const Value* position=b.find("positionUm");
        if (!name || !parent || !position) fail(where+" needs name, parent and positionUm");
        Bone bone;
        bone.name=text(*name,where+" name");
        if (bone.name.empty() || bone.name.size()>64) fail(where+" name must be 1..64 characters");
        if (index.count(bone.name)) fail("duplicate bone "+bone.name);
        const std::string& up=text(*parent,"parent of "+bone.name);
        if (up.empty()) {
            if (!rig.bones.empty()) fail("only the first bone may have no parent ("+bone.name+")");
        } else {
            auto it=index.find(up);
            if (it==index.end()) fail("parent "+up+" of "+bone.name+" must be listed earlier");
            bone.parent=it->second;
        }
        if (!position->isArray() || position->arr.size()!=3) fail("positionUm of "+bone.name+" must be [x,y,z]");
        const int64_t lim=1000000000;
        bone.rest={integer(position->arr[0],"positionUm of "+bone.name,-lim,lim)*1e-6,
                   integer(position->arr[1],"positionUm of "+bone.name,-lim,lim)*1e-6,
                   integer(position->arr[2],"positionUm of "+bone.name,-lim,lim)*1e-6};
        if (rig.bones.empty() && bone.parent!=-1) fail("the first bone must be the root");
        index[bone.name]=int(rig.bones.size());
        rig.bones.push_back(std::move(bone));
    }
    auto lookup=[&](const Value& v,const std::string& field) {
        const std::string& name=text(v,field);
        auto it=index.find(name);
        if (it==index.end()) fail(field+" names unknown bone "+name);
        return it->second;
    };
    const Value* legs=obj.find("legs");
    if (!legs || !legs->isArray()) fail("legs must be an array of bone-name arrays");
    if (legs->arr.size()<2 || legs->arr.size()>16) fail("legs must list 2..16 chains");
    for (const auto& chain : legs->arr) {
        const std::string where="leg "+std::to_string(rig.legs.size());
        if (!chain.isArray() || chain.arr.size()<3 || chain.arr.size()>7) fail(where+" must list 3..7 bone names");
        std::vector<int> ids;
        for (const auto& b : chain.arr) ids.push_back(lookup(b,where));
        rig.legs.push_back(std::move(ids));
    }
    if (auto v=obj.find("body")) rig.body=lookup(*v,"body");
    if (auto v=obj.find("head")) rig.head=lookup(*v,"head");
    if (auto v=obj.find("tail")) rig.tail=lookup(*v,"tail");

    Result r;
    try {
        r=solve(rig,options);
    } catch (const std::invalid_argument& e) {
        fail(e.what());
    }
    auto us=[](double seconds){return Value::number(int64_t(std::llround(seconds*1e6)));};
    auto out=Value::object();
    out.set("schema",Value::number(1)).set("method",Value::string("gait"))
       .set("pattern",Value::string(r.pattern)).set("legCount",Value::number(int64_t(r.legs.size())))
       .set("cycleUs",us(r.cycle)).set("strideUm",us(r.stride)).set("speedUmPerSecond",us(r.speed))
       .set("froudePermille",Value::number(froude))
       .set("dutyPermille",Value::number(int64_t(std::llround(r.duty*1000))))
       .set("crouchUm",us(r.crouch)).set("reachLimited",Value::boolean_(r.reachLimited));
    auto legRows=Value::array();
    for (const auto& g : r.legs) {
        auto row=Value::object();
        row.set("chain",Value::number(g.chain)).set("side",Value::number(g.side))
           .set("order",Value::number(g.order))
           .set("phasePermille",Value::number(int64_t(std::llround(g.phase*1000))));
        legRows.push(std::move(row));
    }
    out.set("legs",std::move(legRows));
    auto clips=Value::array();
    for (const auto& c : r.clips) {
        auto clip=Value::object();
        auto times=Value::array();
        for (auto t : c.timesUs) times.push(Value::number(t));
        clip.set("name",Value::string(c.name)).set("loop",Value::boolean_(c.loop))
            .set("timesUs",std::move(times)).set("rotations",rotations(c,rig))
            .set("translations",translations(c,rig));
        clips.push(std::move(clip));
    }
    out.set("clips",std::move(clips));
    auto checks=Value::object();
    checks.set("maxStanceSlipUm",us(r.checks.maxStanceSlip))
          .set("maxLengthErrorUm",us(r.checks.maxLengthError))
          .set("minContacts",Value::number(r.checks.minContacts))
          .set("unreachable",Value::number(r.checks.unreachable));
    out.set("checks",std::move(checks));
    if (options.gaits) {
        auto rows=Value::array();
        for (const auto& g : r.gaits) {
            auto row=Value::object();
            row.set("name",Value::string(g.name)).set("pattern",Value::string(g.pattern))
               .set("froudePermille",Value::number(int64_t(std::llround(g.froude*1000))))
               .set("speedUmPerSecond",us(g.speed)).set("strideUm",us(g.stride)).set("cycleUs",us(g.cycle))
               .set("dutyPermille",Value::number(int64_t(std::llround(g.duty*1000))))
               .set("reachLimited",Value::boolean_(g.reachLimited));
            rows.push(std::move(row));
        }
        out.set("gaits",std::move(rows))
           .set("massGrams",Value::number(int64_t(std::llround(r.mass*1000))))
           .set("loadPermille",Value::number(int64_t(std::llround(r.load*1000))));
    }
    if (options.actions) {
        auto a=Value::object();
        a.set("jumpHeightUm",us(r.jumpHeight)).set("jumpDistanceUm",us(r.jumpDistance))
         .set("jumpAirUs",us(r.jumpAir)).set("climbSpeedUmPerSecond",us(r.climbSpeed))
         .set("paddleSpeedUmPerSecond",us(r.paddleSpeed));
        out.set("actions",std::move(a));
    }
    return plugins::json::dump(out);
}

} // namespace aiverse::genesis::gait
