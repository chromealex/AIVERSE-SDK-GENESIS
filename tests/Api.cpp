// Public API contract (src/Api.h, docs/api.md): the `api` method, the reply schema of every
// method, schema pins, and the documentation table. Runs on the packaged plugin in both modes.
//   api<mode> <docs/api.md>
#include "Api.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>

using namespace aiverse;
namespace json=plugins::json;
namespace api=genesis::api;

namespace {
int failures=0;
void check(bool ok,const std::string& what) {
    if (!ok) { ++failures; std::cerr<<"FAIL "<<what<<"\n"; }
}

plugins::Result invoke(const std::string& method,const std::string& args) {
    int calls=0;
    plugins::Result result;
    plugins::call("genesis",method,args,[&](const auto& r){++calls;result=r;});
    plugins::pump();
    plugins::pump();
    if (calls!=1) throw std::runtime_error(method+": no reply");
    return result;
}

// A two-legged rig small enough for a test (docs/gait.md).
const char* biped=R"({"bones":[{"name":"root","parent":"","positionUm":[0,900000,0]},)"
    R"({"name":"legR_hip","parent":"root","positionUm":[0,900000,120000]},)"
    R"({"name":"legR_knee","parent":"legR_hip","positionUm":[0,450000,120000]},)"
    R"({"name":"legR_foot","parent":"legR_knee","positionUm":[0,0,120000]},)"
    R"({"name":"legL_hip","parent":"root","positionUm":[0,900000,-120000]},)"
    R"({"name":"legL_knee","parent":"legL_hip","positionUm":[0,450000,-120000]},)"
    R"({"name":"legL_foot","parent":"legL_knee","positionUm":[0,0,-120000]}],)"
    R"("legs":[["legR_hip","legR_knee","legR_foot"],["legL_hip","legL_knee","legL_foot"]],"body":"root"})";

bool schemaMatches(const json::Value& reply,const api::Method& m) {
    const auto& s=reply["schema"];
    if (m.tag) return s.type==json::Value::Type::String && s.s==m.tag;
    return s.type==json::Value::Type::Number && s.i64(-1)==m.schema;
}
} // namespace

int main(int argc,char** argv) {
    // 1. The `api` method lists exactly the contract table.
    const auto self=invoke("api","{}");
    check(self.ok,"api call");
    const auto listing=json::parseOr(self.data);
    check(listing["schema"].i64()==1 && listing["sdk"].str()==api::sdkVersion,"api header");
    check(listing["license"].str()=="Apache-2.0","api license");
    check(listing["methods"].arr.size()==api::methods.size(),"api lists every method");
    for (std::size_t i=0;i<api::methods.size() && i<listing["methods"].arr.size();++i) {
        const auto& row=listing["methods"].arr[i];
        const auto& m=api::methods[i];
        check(row["name"].str()==m.name && row["schema"].i64()==m.schema && row["oldest"].i64()==m.oldest,
              std::string("api row ")+m.name);
        check(m.oldest>=1 && m.oldest<=m.schema,std::string("oldest within schema for ")+m.name);
    }
    check(!invoke("nonexistent","{}").ok,"unknown method fails");

    // 2. Every method replies with the schema the table declares.
    const auto plans=json::parseOr(invoke("bodyplan","{}").data);
    const auto& plan=plans["plans"].arr.empty() ? json::Value::object() : plans["plans"].arr[0];
    const std::string vector=json::dump(plan["vector"]);
    const std::map<std::string,std::string> requests{
        {"api","{}"},{"world","{}"},{"bodyplan","{}"},{"plantplan","{}"},{"biomes","{}"},{"exoplanet",R"({"planet":"earth"})"},{"history",R"({"epochs":256})"},{"atlas",R"({"planet":"earth","epochs":256})"},{"symbiosis","{}"},{"depths","{}"},{"microfauna","{}"},{"voice","{}"},{"sapience","{}"},{"coat","{}"},{"wildlife","{}"},{"wildflora","{}"},
        {"ecosystem",R"({"seed":"api","capacity":8,"windows":64,"every":0})"},
        {"gait",biped},
        {"morphospace",R"({"seed":7,"vector":)"+vector+"}"},
        {"simulate","{}"},{"generate","{}"},{"anatomy","{}"},{"grow","{}"},{"biosphere","{}"},
        {"fauna","{}"},{"origins","{}"},{"physiology","{}"}};
    std::map<std::string,std::string> plain;
    for (const auto& m : api::methods) {
        auto it=requests.find(m.name);
        check(it!=requests.end(),std::string("test has a request for ")+m.name);
        if (it==requests.end()) continue;
        const auto r=invoke(m.name,it->second);
        check(r.ok,std::string(m.name)+" succeeds: "+r.error);
        if (!r.ok) continue;
        plain[m.name]=r.data;
        const auto reply=json::parseOr(r.data);
        check(schemaMatches(reply,m),std::string(m.name)+" reply schema matches src/Api.h (got "+
              json::dump(reply["schema"])+"); bump the table, CHANGELOG.md and docs/api.md together");
    }

    // 3. Schema pins: current and oldest pass with an identical reply, anything else fails with a reason.
    for (const auto& m : api::methods) {
        if (m.name==std::string("api") || !plain.count(m.name)) continue;
        auto pinned=[&](const std::string& pin) {
            auto obj=json::parseOr(requests.at(m.name));
            obj.set("schema",json::parseOr(pin,json::Value::number(pin)));
            return invoke(m.name,json::dump(obj));
        };
        for (int s : {m.oldest,m.schema}) {
            const auto r=pinned(std::to_string(s));
            check(r.ok && r.data==plain[m.name],std::string(m.name)+" accepts pin "+std::to_string(s));
        }
        if (m.tag) check(pinned(std::string("\"")+m.tag+"\"").ok,std::string(m.name)+" accepts its tag");
        const auto newer=pinned(std::to_string(m.schema+1));
        check(!newer.ok && newer.error.find("compatible from")!=std::string::npos,std::string(m.name)+" rejects a newer pin");
        if (m.oldest>1) check(!pinned(std::to_string(m.oldest-1)).ok,std::string(m.name)+" rejects an older pin");
        check(!pinned("\"x\"").ok,std::string(m.name)+" rejects a foreign tag");
    }

    // 4. Migrations: steps bring a reply below `oldest`, chained, and only without gaps.
    {
        using V=json::Value;
        static constexpr api::Method fake{"fake",3,3,nullptr,api::Stability::Stable};
        static constexpr std::array<api::Step,2> chain{{
            {"fake",3,[](V& r){ V out=V::object(); for (auto& m : r.obj) if (m.first!="c") out.set(m.first,m.second); r=out; }},
            {"fake",2,[](V& r){ V out=V::object(); for (auto& m : r.obj) out.set(m.first=="b2" ? "b" : m.first,m.second); r=out; }},
        }};
        check(api::floor(fake,chain)==1,"chained steps reach schema 1");
        check(api::floor(fake,std::array<api::Step,1>{{chain[1]}})==3,"a step below a gap does not count");
        const auto pinned=api::admit(fake,R"({"x":1,"schema":1})",chain);
        check(pinned.target==1 && pinned.args==R"({"x":1})","a pin at the floor is admitted");
        const auto down=api::migrate(fake,1,R"({"schema":3,"a":1,"b2":2,"c":3})",chain);
        check(down==R"({"schema":1,"a":1,"b":2})","reply migrated 3 -> 1: "+down);
        check(api::migrate(fake,3,"{\"schema\":3}",chain)=="{\"schema\":3}","a current pin passes unchanged");
        bool threw=false;
        try { api::admit(fake,R"({"schema":1})",std::array<api::Step,1>{{chain[0]}}); } catch (const std::invalid_argument&) { threw=true; }
        check(threw,"a pin below the floor fails");
        for (const auto& m : api::methods) check(api::floor(m)==m.oldest || api::floor(m)<m.oldest,std::string("floor of ")+m.name);
        for (const auto& row : listing["methods"].arr) check(row.find("floor")!=nullptr,"api rows carry floor");
    }

    // 5. docs/api.md carries one table row per method: | `name` | schema | stability |
    if (argc>1) {
        std::ifstream in(argv[1]);
        std::stringstream text;
        text<<in.rdbuf();
        const auto doc=text.str();
        check(!doc.empty(),"docs/api.md readable");
        check(doc.find(std::string("SDK ")+api::sdkVersion)!=std::string::npos,"docs/api.md names the SDK version");
        for (const auto& m : api::methods) {
            const std::string schema=m.tag ? std::string("`")+m.tag+"`" : std::to_string(m.schema);
            const std::string row=std::string("| `")+m.name+"` | "+schema+" | "+std::to_string(m.oldest)+" | "+
                                  api::name(m.stability)+" |";
            check(doc.find(row)!=std::string::npos,"docs/api.md row: "+row);
        }
    }
    if (failures) { std::cerr<<failures<<" API contract failures\n"; return 1; }
    std::cout<<"api contract: "<<api::methods.size()<<" methods, SDK "<<api::sdkVersion<<"\n";
    return 0;
}
