#pragma once
// Morphospace PBR materials (port of morphospace/materials.py and covers.py):
// one material per resolved surface token, in traits.COVERS order.
#include "MorphSurface.h"
#include "MorphTextures.h"

namespace aiverse::genesis::morph {

struct Material {
    std::string token;
    double roughness = 0;
    TileMaps maps;
    bool normalMap = false;
};

struct Materials {
    std::vector<Material> materials;
    std::vector<int> faceMaterials;
};

inline double roughnessOf(const std::string& cover) {
    static const std::map<std::string, double> profile = {
        {"smooth", .54}, {"scales", .46}, {"fur", .96},  {"feathers", .76}, {"shell", .49},  {"cloth", .89},
        {"bark", .94},   {"ribs", .66},   {"skin", .61}, {"leaf", .58},     {"chitin", .39}, {"mucous", .24}};
    auto it = profile.find(cover);
    require(it != profile.end(), "unknown cover");
    return it->second;
}

// materials.resolve: refine the cover by the organ role.
inline std::string resolveCover(const std::string& cover, const std::string& role) {
    roughnessOf(cover);
    std::vector<std::string> animal = {"body", "neck", "head", "sensor", "feather"};
    animal.insert(animal.end(), KINDS.begin(), KINDS.end());
    const std::vector<std::string> plant = {"stem", "branch", "rib", "leaf", "leaflet", "trap", "tooth", "pitcher", "lid"};
    bool isAnimal = std::find(animal.begin(), animal.end(), role) != animal.end();
    require(isAnimal || std::find(plant.begin(), plant.end(), role) != plant.end(), "PBR: organ role");
    auto in = [&](std::initializer_list<const char*> set) {
        for (auto* s : set)
            if (role == s) return true;
        return false;
    };
    if (in({"leaf", "leaflet", "blade", "trap", "tooth", "pitcher", "lid"})) return "leaf";
    if (role == "feather") return "feathers";
    if (in({"sensor", "tentacle", "fin"})) return "mucous";
    if (in({"beak", "horn", "spine", "antenna", "plate"})) return "chitin";
    if (cover == "smooth" && in({"body", "neck", "head", "tail"})) return "mucous";
    if (cover == "shell" && isAnimal) return "chitin";
    if (cover == "cloth" && in({"head", "neck", "digit"})) return "skin";
    return cover;
}

// materials.build: tangents present -> normal maps. Python requires every part
// to own faces (Q1); here a part without faces (hidden inside another by an
// implicit mesher) simply gets no material, which is identical otherwise.
inline Materials buildMaterials(const Plan& plan, const Surface& surface, std::uint32_t seed) {
    require(surface.faceParts.size()*3 == surface.indices.size(), "PBR: face coverage");
    std::vector<char> used(plan.parts.size(), 0);
    for (int p : surface.faceParts) {
        require(p >= 0 && p < (int)plan.parts.size(), "PBR: face coverage");
        used[p] = 1;
    }
    size_t count = surface.positions.size();
    require(count && surface.uvs.size() == count, "PBR: UVs");
    for (size_t i = 0; i < surface.indices.size(); i += 3) {
        const Vec2 &a = surface.uvs[surface.indices[i]], &b = surface.uvs[surface.indices[i+1]],
                   &c = surface.uvs[surface.indices[i+2]];
        double area = (b[0]-a[0])*(c[1]-a[1]) - (b[1]-a[1])*(c[0]-a[0]);
        require(std::isfinite(area) && area != 0, "PBR: UV area");
    }
    bool normal = !surface.tangents.empty();
    if (normal) {
        require(surface.tangents.size() == count && surface.normals.size() == count, "PBR: tangent coverage");
        for (size_t i = 0; i < count; ++i) {
            auto& t = surface.tangents[i];
            auto& n = surface.normals[i];
            require((t[3] == 1 || t[3] == -1) && std::fabs(pyHypot(Vec3{t[0], t[1], t[2]}) - 1) <= 1e-4 &&
                        std::fabs(pyHypot(n) - 1) <= 1e-4 && std::fabs(t[0]*n[0] + t[1]*n[1] + t[2]*n[2]) <= 1e-4,
                    "PBR: tangent frame");
        }
    }
    std::vector<std::string> tokens;
    for (size_t i = 0; i < plan.parts.size(); ++i)
        tokens.push_back(used[i] ? resolveCover(plan.parts[i].cover, plan.parts[i].role) : std::string());
    Materials out;
    std::map<std::string, int> index;
    for (auto& c : COVERS)
        if (std::find(tokens.begin(), tokens.end(), c) != tokens.end()) {
            index[c] = (int)out.materials.size();
            out.materials.push_back({c, roughnessOf(c), tileMaps(c, seed), normal});
        }
    for (int p : surface.faceParts) out.faceMaterials.push_back(index.at(tokens[p]));
    return out;
}

}  // namespace aiverse::genesis::morph
