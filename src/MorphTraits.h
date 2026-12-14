#pragma once
// morphospace/1 trait vector: schema validation and defaults (morphospace/traits.py).
#include "MorphCommon.h"
#include "engine/platform/PluginJson.h"
#include <algorithm>
#include <charconv>
#include <locale>
#include <map>
#include <set>
#include <sstream>

namespace aiverse::genesis::morph {

using Json = plugins::json::Value;
inline constexpr const char* VERSION = "morphospace/1";
inline const std::vector<std::string> COVERS = {"smooth", "scales", "fur", "feathers", "shell", "cloth",
                                                "bark", "ribs", "skin", "leaf", "chitin", "mucous"};
inline const std::vector<std::string> KINDS = {"limb", "fin", "wing", "tentacle", "antenna", "spine", "blade",
                                               "tail", "beak", "digit", "horn", "flap",
                                               "membrane", "plate", "trap", "pitcher"};

struct Appendage {
    std::string kind, layout = "paired";
    int count = 1, segments = 3, digits = 0;
    double position = .5, spacing = 0, length = .25, width = .05, depth = .05;
    double yaw = PI / 2, pitch = 0, bend = 0, taper = .15;
    Vec3 color{.45, .32, .21};
};

struct Traits {
    double plant = 0;
    std::string symmetry = "bilateral", cover = "smooth";
    int rays = 8, segments = 8, ribs = 0, sensors = 2, axes = 1, orders = 0, branches = 0, leaves = 0,
        leafDivisions = 0;
    double length = 1, width = .25, depth = .3, tilt = 0, bend = 0, taper = .2, head = .2, neck = .1, tail = .2;
    Vec3 color{.45, .32, .21}, accent{.75, .62, .45}, leafColor{.12, .48, .07};
    double sensorSize = .06, sensorPosition = .9, spread = .4, branchStart = .3, branchAngle = .7,
           branchScale = .55, leafLength = .12, leafWidth = .04, leafAngle = .6, leafBend = .3, variation = .1;
    std::vector<Appendage> appendages;
};

namespace detail {
inline bool isInteger(const Json& v) {
    return v.type == Json::Type::Number && v.s.find_first_of(".eE") == std::string::npos;
}
inline double number(const Json& v) {
    double x = 0;
#if defined(__APPLE__) && defined(_LIBCPP_VERSION)
    // Apple libc++ before the macOS 26 SDK has no floating-point from_chars; the classic-locale
    // stream parse is correctly rounded there too (strtod_l).
    std::istringstream in(v.s);
    in.imbue(std::locale::classic());
    in >> x;
    require(!in.fail() && in.peek() == std::char_traits<char>::eof(), "invalid number");
#else
    auto [p, ec] = std::from_chars(v.s.data(), v.s.data() + v.s.size(), x);
    require(ec == std::errc{} && p == v.s.data() + v.s.size(), "invalid number");
#endif
    return x;
}
struct Reader {
    const Json& obj;
    std::string path;
    std::set<std::string> known;
    const Json* get(const std::string& key) {
        known.insert(key);
        return obj.find(key);
    }
    void real(const std::string& key, double& out, double lo, double hi) {
        if (auto* v = get(key)) {
            require(v->type == Json::Type::Number, (path + "." + key + " invalid type or range").c_str());
            double x = number(*v);
            if (!(lo <= x && x <= hi)) fail(path + "." + key + " invalid type or range");
            out = x == 0 ? 0. : x;
        }
    }
    void integer(const std::string& key, int& out, int lo, int hi) {
        if (auto* v = get(key)) {
            if (!isInteger(*v)) fail(path + "." + key + " invalid type or range");
            double x = number(*v);
            if (!(lo <= x && x <= hi)) fail(path + "." + key + " invalid type or range");
            out = (int)x;
        }
    }
    void text(const std::string& key, std::string& out, const std::vector<std::string>& allowed) {
        if (auto* v = get(key)) {
            if (v->type != Json::Type::String || std::find(allowed.begin(), allowed.end(), v->s) == allowed.end())
                fail(path + "." + key + " unknown value");
            out = v->s;
        }
    }
    void rgb(const std::string& key, Vec3& out) {
        if (auto* v = get(key)) {
            if (!v->isArray() || v->arr.size() != 3) fail(path + "." + key + " array size");
            for (int i = 0; i < 3; ++i) {
                const auto& c = v->arr[i];
                if (c.type != Json::Type::Number) fail(path + "." + key + " invalid type or range");
                double x = number(c);
                if (!(0 <= x && x <= 1)) fail(path + "." + key + " invalid type or range");
                out[i] = x == 0 ? 0. : x;
            }
        }
    }
    void finish() {
        std::set<std::string> seen;
        for (auto& m : obj.obj) {
            if (!seen.insert(m.first).second) fail("duplicate trait key");
            if (!known.count(m.first)) fail(path + " missing or unexpected fields");
        }
    }
};
} // namespace detail

inline Traits validate(const Json& vector) {
    using detail::Reader;
    if (!vector.isObject()) fail("vector missing or unexpected fields");
    Reader r{vector, "vector"};
    Traits t;
    std::string version = VERSION;
    r.text("version", version, {VERSION});
    if (!vector.find("version") || !vector.find("plant")) fail("vector missing or unexpected fields");
    r.real("plant", t.plant, 0, 1);
    r.text("symmetry", t.symmetry, {"bilateral", "radial", "asymmetric"});
    r.integer("rays", t.rays, 1, 64);
    r.integer("segments", t.segments, 1, 128);
    r.real("length", t.length, .001, 200);
    r.real("width", t.width, .001, 100);
    r.real("depth", t.depth, .001, 100);
    r.real("tilt", t.tilt, -PI, PI);
    r.real("bend", t.bend, -PI, PI);
    r.real("taper", t.taper, .001, 2);
    r.real("head", t.head, 0, 2);
    r.real("neck", t.neck, 0, 2);
    r.real("tail", t.tail, 0, 4);
    r.text("cover", t.cover, COVERS);
    r.integer("ribs", t.ribs, 0, 64);
    r.rgb("color", t.color);
    r.rgb("accent", t.accent);
    r.integer("sensors", t.sensors, 0, 64);
    r.real("sensorSize", t.sensorSize, 0, 1);
    r.real("sensorPosition", t.sensorPosition, 0, 1);
    if (auto* list = r.get("appendages")) {
        if (!list->isArray() || list->arr.size() > 32) fail("vector.appendages array size");
        for (size_t i = 0; i < list->arr.size(); ++i) {
            const auto& item = list->arr[i];
            std::string path = "vector.appendages[" + std::to_string(i) + "]";
            if (!item.isObject() || !item.find("kind")) fail(path + " missing or unexpected fields");
            Reader a{item, path};
            Appendage g;
            a.text("kind", g.kind, KINDS);
            a.text("layout", g.layout, {"paired", "single", "ring"});
            a.integer("count", g.count, 1, 32);
            a.real("position", g.position, 0, 1);
            a.real("spacing", g.spacing, 0, 1);
            a.real("length", g.length, .0001, 100);
            a.real("width", g.width, .0001, 100);
            a.real("depth", g.depth, .0001, 100);
            a.integer("segments", g.segments, 1, 32);
            a.real("yaw", g.yaw, -PI, PI);
            a.real("pitch", g.pitch, -PI, PI);
            a.real("bend", g.bend, -PI, PI);
            a.real("taper", g.taper, .001, 2);
            a.integer("digits", g.digits, 0, 12);
            a.rgb("color", g.color);
            a.finish();
            t.appendages.push_back(g);
        }
    }
    r.integer("axes", t.axes, 1, 64);
    r.real("spread", t.spread, 0, PI);
    r.integer("orders", t.orders, 0, 6);
    r.integer("branches", t.branches, 0, 32);
    r.real("branchStart", t.branchStart, 0, 1);
    r.real("branchAngle", t.branchAngle, 0, PI);
    r.real("branchScale", t.branchScale, .01, 1);
    r.integer("leaves", t.leaves, 0, 128);
    r.real("leafLength", t.leafLength, .0001, 100);
    r.real("leafWidth", t.leafWidth, .0001, 100);
    r.real("leafAngle", t.leafAngle, -PI, PI);
    r.real("leafBend", t.leafBend, -PI, PI);
    r.integer("leafDivisions", t.leafDivisions, 0, 32);
    r.rgb("leafColor", t.leafColor);
    r.real("variation", t.variation, 0, 1);
    r.finish();
    return t;
}

inline Traits parseTraits(const std::string& text) {
    Json v;
    std::string error;
    if (!plugins::json::parse(text, v, &error)) fail("invalid trait JSON: " + error);
    return validate(v);
}

} // namespace aiverse::genesis::morph
