#pragma once
// Stable ids of atlas species and mesh forms (method `atlas`, Atlas.h), and how to find a saved id
// again after the model has changed.
//
// Before id scheme 2 a species id was its position or its history line ("a17", "p0", "m1", "f3"):
// any change to the exoplanet, biome or history model renumbered them, so game saves, links into
// the atlas page and examples broke. Scheme 2 builds an id from what the species *is*:
//
//   animal   a.<niche>.<topology>.<home biome>        a.grazer.endo-endotherm-fur-2-0.broadleaf-forest-temperate-n
//   plant    p.<layer>.<habit>.<stem>.<leaf>          p.canopy.tree.wood.broad
//   microbe  m.<habitat>                              m.surface
//   form     f.<form key>                             f.grazer.endo-endotherm-fur-2-0.14
//
// The home biome of an animal is the biome of largest area among those its line holds, written as
// kind, Koppen zone and hemisphere (-n, -s, none for a tidally locked ring); `planet` when the atlas
// has no biomes. Two different species that would get the same id (two lines of one niche and body
// plan in two runs of the same biome kind) get `~2`, `~3` in order of the home biome's latitude
// (south to north), then area. Only names and integers go in, so ids are identical on every OS and
// in both numeric modes.
//
// What keeps an id: a new seed, epochs, other catalogue values, retuned climate or prices, a
// different line number, mass, colours, abundance — as long as the niche, the body topology and the
// home biome kind stay. What changes it: the species becomes another body plan (topology), moves its
// main range to another biome kind or zone, or (plants) changes habit, stem or leaf. Then `resolve`
// finds the closest species: same kingdom and niche (layer), then most matching parts.
//
// Mesh form ids include the size class (x1.6), so a form id changes when the species' mass crosses a
// class; follow a species' `mesh` rather than storing form ids.
#include <cstddef>
#include <string>
#include <vector>

namespace aiverse::genesis::atlasid {

inline constexpr int kScheme=2;

// Lower-case letters and digits; anything else becomes one '-', none at the ends.
inline std::string slug(const std::string& s) {
    std::string out;
    bool dash=false;
    for (unsigned char c : s) {
        if (c>='A' && c<='Z') c=static_cast<unsigned char>(c-'A'+'a');
        if ((c>='a' && c<='z') || (c>='0' && c<='9')) {
            if (dash && !out.empty()) out+='-';
            out+=char(c);
            dash=false;
        } else dash=true;
    }
    return out;
}

inline std::string join(char kingdom,const std::vector<std::string>& parts) {
    std::string out(1,kingdom);
    for (const auto& p : parts) out+="."+slug(p);
    return out;
}

// hemisphere: 1 north, -1 south, 0 locked ring.
inline std::string biomeToken(const std::string& kind,const std::string& zone,int hemisphere) {
    return slug(kind)+"-"+slug(zone)+(hemisphere>0 ? "-n" : hemisphere<0 ? "-s" : "");
}
inline std::string animal(const std::string& niche,const std::string& topology,const std::string& home) {
    return join('a',{niche,topology,home});
}
inline std::string plant(const std::string& layer,const std::string& habit,const std::string& stem,const std::string& leaf) {
    return join('p',{layer,habit,stem,leaf});
}
inline std::string microbe(const std::string& habitat) { return join('m',{habitat}); }
// parts: niche, topology, size class (animals; planet-wide atlases have no size class) or the
// plant's layer, habit, stem and leaf.
inline std::string form(const std::vector<std::string>& parts) { return join('f',parts); }

// Old ids: a<line>, p<n>, m<n>, f<n>, l<line>.
inline bool legacy(const std::string& id) {
    if (id.size()<2 || id.find('.')!=std::string::npos) return false;
    for (std::size_t k=1;k<id.size();++k) if (id[k]<'0' || id[k]>'9') return false;
    return id[0]=='a' || id[0]=='p' || id[0]=='m' || id[0]=='f' || id[0]=='l';
}

// The parts of a scheme-2 id: kingdom letter, then the dot-separated parts, `~n` dropped.
struct Parts { char kingdom=0; std::vector<std::string> p; };
inline Parts parse(const std::string& id) {
    Parts out;
    if (id.size()<3 || id[1]!='.') return out;
    out.kingdom=id[0];
    std::string body=id.substr(2);
    if (const auto t=body.rfind('~'); t!=std::string::npos) body.resize(t);
    std::string cur;
    for (char c : body) { if (c=='.') { out.p.push_back(cur); cur.clear(); } else cur+=c; }
    out.p.push_back(cur);
    return out;
}

// Dash-separated words two tokens share, from the start (biome kind before zone and hemisphere).
inline int shared(const std::string& a,const std::string& b) {
    auto words=[](const std::string& s) {
        std::vector<std::string> w;
        std::string cur;
        for (char c : s) { if (c=='-') { w.push_back(cur); cur.clear(); } else cur+=c; }
        w.push_back(cur);
        return w;
    };
    const auto x=words(a), y=words(b);
    int n=0;
    for (const auto& u : x) for (const auto& v : y) if (u==v) { ++n; break; }
    return n;
}

enum class Match { none, exact, legacy, nearest };
inline const char* name(Match m) {
    switch (m) {
        case Match::exact: return "exact";
        case Match::legacy: return "legacy";
        case Match::nearest: return "nearest";
        default: return "none";
    }
}
struct Resolution { int index=-1; Match match=Match::none; };

// Find `id` among the species of one atlas: `ids` are their scheme-2 ids, `legacyIds` their
// scheme-1 ids in the same reply (may be empty). An old-scheme id only matches the legacy id of the
// same reply: line numbers mean nothing in another model version, so a game that saved old ids
// should save them with the atlas they came from, or migrate once with that atlas (see docs/atlas.md).
// A scheme-2 id that is gone resolves to the closest species of the same kingdom and niche (animals)
// or layer (plants); any microbe stands in for a microbe. Ties: first in reply order.
inline Resolution resolve(const std::string& id,const std::vector<std::string>& ids,const std::vector<std::string>& legacyIds={}) {
    Resolution r;
    for (std::size_t k=0;k<ids.size();++k) if (ids[k]==id) { r.index=int(k); r.match=Match::exact; return r; }
    if (legacy(id)) {
        for (std::size_t k=0;k<legacyIds.size() && k<ids.size();++k)
            if (legacyIds[k]==id) { r.index=int(k); r.match=Match::legacy; return r; }
        return r;
    }
    const auto want=parse(id);
    if (!want.kingdom || want.p.empty()) return r;
    int best=-1;
    for (std::size_t k=0;k<ids.size();++k) {
        const auto has=parse(ids[k]);
        if (has.kingdom!=want.kingdom || has.p.empty()) continue;
        int score=0;
        if (want.kingdom=='a' || want.kingdom=='p' || want.kingdom=='f') {
            if (has.p[0]!=want.p[0]) continue;   // niche or layer must hold
            for (std::size_t i=1;i<want.p.size() && i<has.p.size();++i) {
                if (has.p[i]==want.p[i]) score+=100*int(want.p.size()-i);   // earlier parts weigh more
                else score+=shared(has.p[i],want.p[i]);
            }
        } else if (has.p==want.p) score=1;
        if (score>best) { best=score; r.index=int(k); r.match=Match::nearest; }
    }
    return r;
}

} // namespace aiverse::genesis::atlasid
