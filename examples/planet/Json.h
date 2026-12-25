#pragma once
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include "Ground.h"

namespace genesis::planet {

// Every number, word and switch of a JSON text under its path: "air.starK", "ground.soil.0". Our own files only: a text
// that is not JSON gives fewer entries, never a fault.
class Json {
public:
    explicit Json(std::string_view text) : t(text) { value({},0); }
    double number(const std::string& path,double other=0) const {
        const auto i=all.find(path);
        if (i==all.end()) return other;
        char* end=nullptr;
        const double v=std::strtod(i->second.c_str(),&end);      // from_chars reads no doubles in Apple's library
        return end==i->second.c_str() ? other : v;
    }
    std::string word(const std::string& path) const { const auto i=all.find(path); return i==all.end() ? std::string() : i->second; }
    bool yes(const std::string& path) const { return word(path)=="true"; }
    bool has(const std::string& path) const { return all.contains(path); }
    Color color(const std::string& path,Color other) const {
        if (!has(path+".2")) return other;
        return {float(number(path+".0")),float(number(path+".1")),float(number(path+".2"))};
    }

private:
    std::string_view t;
    std::size_t at=0;
    std::map<std::string,std::string> all;
    void blank() { while (at<t.size() && (t[at]==' ' || t[at]=='\n' || t[at]=='\r' || t[at]=='\t')) ++at; }
    bool take(char c) { blank(); if (at<t.size() && t[at]==c) { ++at; return true; } return false; }
    std::string text() {
        std::string s;
        while (at<t.size() && t[at]!='"') { if (t[at]=='\\') ++at; if (at<t.size()) s+=t[at++]; }
        ++at;
        return s;
    }
    void value(const std::string& path,int depth) {
        if (depth>16) { at=t.size(); return; }
        const auto below=[&](const std::string& name) { return path.empty() ? name : path+"."+name; };
        if (take('{')) {
            while (at<t.size() && !take('}')) { take(','); if (!take('"')) { at=t.size(); return; } const auto name=text(); take(':'); value(below(name),depth+1); }
        } else if (take('[')) {
            for (int i=0;at<t.size() && !take(']');++i) { take(','); value(below(std::to_string(i)),depth+1); }
        } else if (take('"')) all[path]=text();
        else {
            const auto from=at;
            while (at<t.size() && t[at]!=',' && t[at]!='}' && t[at]!=']' && t[at]>' ') ++at;
            if (at==from) { at=t.size(); return; }
            all[path]=std::string(t.substr(from,at-from));
        }
    }
};

} // namespace genesis::planet
