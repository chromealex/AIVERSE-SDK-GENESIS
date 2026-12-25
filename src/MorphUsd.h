#pragma once
// USD export of an exported body (docs/export.md): the same surface, skeleton, clips and PBR maps
// as the GLB, as a UsdSkel asset.
//
//   writeUsda   text layer + its texture files (relative paths textures/<name>.png)
//   writeUsdz   one .usdz package (uncompressed zip, 64-byte aligned members, root layer first)
//
// Layout: /<name> SkelRoot (metersPerUnit 1, Y up, like glTF)
//           Skeleton   joints by path, bind = rest pivots, rest = local translations
//             <Clip>   one SkelAnimation per clip, every joint every key; the first is bound
//           Mesh       points, normals, st, displayColor, skel:jointIndices/Weights (4 per vertex),
//                      one GeomSubset per (material, part colour)
//           Materials  UsdPreviewSurface per subset: glTF base colour texture scaled by the part
//                      colour (glTF multiplies COLOR_0 in), roughness = G and metallic = B of the
//                      metallic-roughness map, tangent-space normal map
// Plants (static) have no Skeleton and a plain Xform root. Time codes: 60 per second.
#include "MorphGlb.h"
#include <cstdio>
#include <map>

namespace aiverse::genesis::morph {

struct UsdFiles {
    std::string layer;                                     // .usda text
    std::vector<std::pair<std::string, std::string>> files; // relative path, bytes (textures)
};

namespace usdd {
inline std::string num(double x) {
    char b[32];
    std::snprintf(b, sizeof b, "%.9g", x);
    std::string s = b;
    if (s == "-0") s = "0";
    return s;
}
inline std::string v3(const Vec3& p) { return "(" + num(p[0]) + ", " + num(p[1]) + ", " + num(p[2]) + ")"; }
inline std::string translateMatrix(const Vec3& t) {
    return "( (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 1, 0), (" + num(t[0]) + ", " + num(t[1]) + ", " + num(t[2]) + ", 1) )";
}
inline std::string ident(const std::string& s) {
    std::string out;
    for (char c : s) out += std::isalnum((unsigned char)c) || c == '_' ? c : '_';
    if (out.empty() || std::isdigit((unsigned char)out[0])) out = "_" + out;
    return out;
}
// glTF XYZW -> USD quatf (real first).
inline std::string quat(const Vec4& q) { return "(" + num(q[3]) + ", " + num(q[0]) + ", " + num(q[1]) + ", " + num(q[2]) + ")"; }

inline std::uint32_t crc32(const std::string& s) {
    static std::uint32_t table[256];
    static bool ready = false;
    if (!ready) {
        for (std::uint32_t i = 0; i < 256; ++i) {
            std::uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
        ready = true;
    }
    std::uint32_t c = 0xFFFFFFFFu;
    for (unsigned char b : s) c = table[(c ^ b) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}
}  // namespace usdd

inline UsdFiles writeUsda(const std::string& assetName, const Surface& surface, const Skin& skin, const Materials& pbr,
                          const std::vector<AnimClip>& clips, const std::vector<std::string>& boneNames,
                          const Plan& plan, bool skinned) {
    using namespace usdd;
    const std::string name = ident(assetName);
    const double tps = 60;
    require(!skinned || boneNames.size() == skin.bones.size(), "USD bone names");
    UsdFiles out;
    std::string& s = out.layer;
    double end = 0;
    for (auto& c : clips) end = std::max(end, c.times.back());
    s += "#usda 1.0\n(\n    defaultPrim = \"" + name + "\"\n    metersPerUnit = 1\n    upAxis = \"Y\"\n";
    s += "    timeCodesPerSecond = " + num(tps) + "\n    startTimeCode = 0\n    endTimeCode = " + num(std::ceil(end*tps)) + "\n";
    s += "    doc = \"AIVERSE GENESIS genesis_export\"\n)\n\n";
    s += std::string("def ") + (skinned ? "SkelRoot" : "Xform") + " \"" + name + "\" (\n    kind = \"component\"\n)\n{\n";
    // Skeleton.
    std::vector<std::string> paths(skin.bones.size());
    if (skinned) {
        for (size_t i = 0; i < skin.bones.size(); ++i) {
            const int p = skin.bones[i].parent;
            paths[i] = (p < 0 ? std::string() : paths[p] + "/") + ident(boneNames[i]);
        }
        std::string joints = "[";
        for (size_t i = 0; i < paths.size(); ++i) joints += (i ? ", \"" : "\"") + paths[i] + "\"";
        joints += "]";
        s += "    def Skeleton \"Skeleton\" (\n        prepend apiSchemas = [\"SkelBindingAPI\"]\n    )\n    {\n";
        s += "        uniform token[] joints = " + joints + "\n";
        s += "        uniform matrix4d[] bindTransforms = [";
        for (size_t i = 0; i < skin.bones.size(); ++i) s += (i ? ", " : "") + translateMatrix(skin.bones[i].pivot);
        s += "]\n        uniform matrix4d[] restTransforms = [";
        for (size_t i = 0; i < skin.bones.size(); ++i) s += (i ? ", " : "") + translateMatrix(skin.bones[i].translation);
        s += "]\n";
        if (!clips.empty()) s += "        rel skel:animationSource = </" + name + "/Skeleton/" + ident(clips[0].name) + ">\n";
        for (auto& c : clips) {
            std::map<int, const std::vector<Vec3>*> tr;
            std::map<int, const std::vector<Vec4>*> rot;
            for (auto& [b, k] : c.translations) tr[b] = &k;
            for (auto& [b, k] : c.rotations) rot[b] = &k;
            s += "\n        def SkelAnimation \"" + ident(c.name) + "\"\n        {\n";
            s += "            uniform token[] joints = " + joints + "\n";
            s += "            float3[] translations.timeSamples = {\n";
            for (size_t f = 0; f < c.times.size(); ++f) {
                s += "                " + num(c.times[f]*tps) + ": [";
                for (size_t j = 0; j < skin.bones.size(); ++j)
                    s += (j ? ", " : "") + v3(tr.count((int)j) ? (*tr[(int)j])[f] : skin.bones[j].translation);
                s += "],\n";
            }
            s += "            }\n            quatf[] rotations.timeSamples = {\n";
            for (size_t f = 0; f < c.times.size(); ++f) {
                s += "                " + num(c.times[f]*tps) + ": [";
                for (size_t j = 0; j < skin.bones.size(); ++j)
                    s += (j ? ", " : "") + quat(rot.count((int)j) ? (*rot[(int)j])[f] : Vec4{0., 0., 0., 1.});
                s += "],\n";
            }
            s += "            }\n            half3[] scales = [";
            for (size_t j = 0; j < skin.bones.size(); ++j) s += j ? ", (1, 1, 1)" : "(1, 1, 1)";
            s += "]\n        }\n";
        }
        s += "    }\n\n";
    }
    // Mesh.
    const size_t n = surface.positions.size();
    s += "    def Mesh \"Mesh\" (\n        prepend apiSchemas = [" + std::string(skinned ? "\"SkelBindingAPI\", " : "") +
         "\"MaterialBindingAPI\"]\n    )\n    {\n";
    s += "        uniform bool doubleSided = 0\n        uniform token orientation = \"rightHanded\"\n";
    s += "        uniform token subdivisionScheme = \"none\"\n";
    Vec3 lo{INFINITY, INFINITY, INFINITY}, hi{-INFINITY, -INFINITY, -INFINITY};
    for (auto& p : surface.positions)
        for (int k = 0; k < 3; ++k) lo[k] = std::min(lo[k], p[k]), hi[k] = std::max(hi[k], p[k]);
    s += "        float3[] extent = [" + v3(lo) + ", " + v3(hi) + "]\n";
    s += "        point3f[] points = [";
    for (size_t i = 0; i < n; ++i) s += (i ? ", " : "") + v3(surface.positions[i]);
    s += "]\n        normal3f[] normals = [";
    for (size_t i = 0; i < n; ++i) s += (i ? ", " : "") + v3(surface.normals[i]);
    s += "] (\n            interpolation = \"vertex\"\n        )\n";
    const size_t faces = surface.faces();
    s += "        int[] faceVertexCounts = [";
    for (size_t f = 0; f < faces; ++f) s += f ? ", 3" : "3";
    s += "]\n        int[] faceVertexIndices = [";
    for (size_t i = 0; i < surface.indices.size(); ++i) s += (i ? ", " : "") + std::to_string(surface.indices[i]);
    s += "]\n        texCoord2f[] primvars:st = [";
    // glTF puts v = 0 at the top of the image, USD at the bottom.
    for (size_t i = 0; i < n; ++i) s += (i ? ", (" : "(") + num(surface.uvs[i][0]) + ", " + num(1 - surface.uvs[i][1]) + ")";
    s += "] (\n            interpolation = \"vertex\"\n        )\n";
    s += "        color3f[] primvars:displayColor = [";
    for (size_t i = 0; i < n; ++i) s += (i ? ", " : "") + v3({surface.colors[i][0], surface.colors[i][1], surface.colors[i][2]});
    s += "] (\n            interpolation = \"vertex\"\n        )\n";
    if (skinned) {
        require(skin.joints.size() == n && skin.weights.size() == n, "USD skin");
        s += "        int[] primvars:skel:jointIndices = [";
        for (size_t i = 0; i < n; ++i)
            for (int k = 0; k < 4; ++k) s += (i || k ? ", " : "") + std::to_string(skin.joints[i][k]);
        s += "] (\n            elementSize = 4\n            interpolation = \"vertex\"\n        )\n";
        s += "        float[] primvars:skel:jointWeights = [";
        for (size_t i = 0; i < n; ++i)
            for (int k = 0; k < 4; ++k) s += (i || k ? ", " : "") + num(skin.weights[i][k]);
        s += "] (\n            elementSize = 4\n            interpolation = \"vertex\"\n        )\n";
        s += "        matrix4d primvars:skel:geomBindTransform = ( (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 1, 0), (0, 0, 0, 1) )\n";
        s += "        rel skel:skeleton = </" + name + "/Skeleton>\n";
    }
    // Subsets per (material, part colour).
    std::map<std::pair<int, std::array<double, 3>>, std::vector<size_t>> groups;
    for (size_t f = 0; f < faces; ++f) {
        const auto& c = plan.parts.at(surface.faceParts[f]).color;
        groups[{pbr.faceMaterials.at(f), {c[0], c[1], c[2]}}].push_back(f);
    }
    std::vector<std::string> subsetMats;
    int k = 0;
    s += "        uniform token subsetFamily:materialBind:familyType = \"partition\"\n";
    for (auto& [key, list] : groups) {
        const std::string sub = ident(pbr.materials[key.first].token) + "_" + std::to_string(k++);
        subsetMats.push_back(sub);
        s += "\n        def GeomSubset \"" + sub + "\" (\n            prepend apiSchemas = [\"MaterialBindingAPI\"]\n        )\n        {\n";
        s += "            uniform token elementType = \"face\"\n            uniform token familyName = \"materialBind\"\n";
        s += "            int[] indices = [";
        for (size_t i = 0; i < list.size(); ++i) s += (i ? ", " : "") + std::to_string(list[i]);
        s += "]\n            rel material:binding = </" + name + "/Materials/" + sub + ">\n        }\n";
    }
    s += "    }\n\n";
    // Materials and textures.
    s += "    def Scope \"Materials\"\n    {\n";
    k = 0;
    for (auto& [key, list] : groups) {
        (void)list;
        const auto& m = pbr.materials[key.first];
        const std::string tok = ident(m.token), sub = subsetMats[k++];
        const std::string base = "textures/" + name + "_" + tok;
        auto file = [&](const std::string& suffix, const std::string& bytes) {
            const std::string path = base + "_" + suffix + ".png";
            bool have = false;
            for (auto& f : out.files) have |= f.first == path;
            if (!have) out.files.push_back({path, bytes});
            return path;
        };
        const std::string color = file("basecolor", m.maps.baseColor), mr = file("metallicroughness", m.maps.metallicRoughness);
        const std::string mp = "/" + name + "/Materials/" + sub;
        s += "        def Material \"" + sub + "\"\n        {\n";
        s += "            token outputs:surface.connect = <" + mp + "/Surface.outputs:surface>\n\n";
        s += "            def Shader \"Surface\"\n            {\n                uniform token info:id = \"UsdPreviewSurface\"\n";
        s += "                color3f inputs:diffuseColor.connect = <" + mp + "/BaseColor.outputs:rgb>\n";
        s += "                float inputs:roughness.connect = <" + mp + "/MetallicRoughness.outputs:g>\n";
        s += "                float inputs:metallic.connect = <" + mp + "/MetallicRoughness.outputs:b>\n";
        if (m.normalMap) s += "                normal3f inputs:normal.connect = <" + mp + "/Normal.outputs:rgb>\n";
        s += "                token outputs:surface\n            }\n\n";
        s += "            def Shader \"St\"\n            {\n                uniform token info:id = \"UsdPrimvarReader_float2\"\n";
        s += "                string inputs:varname = \"st\"\n                float2 outputs:result\n            }\n";
        auto texture = [&](const char* prim, const std::string& path, const char* space, const std::string& scale,
                           const std::string& bias, const char* output) {
            s += std::string("\n            def Shader \"") + prim + "\"\n            {\n                uniform token info:id = \"UsdUVTexture\"\n";
            s += "                asset inputs:file = @" + path + "@\n";
            s += std::string("                token inputs:sourceColorSpace = \"") + space + "\"\n";
            s += "                float2 inputs:st.connect = <" + mp + "/St.outputs:result>\n";
            s += "                token inputs:wrapS = \"repeat\"\n                token inputs:wrapT = \"repeat\"\n";
            if (!scale.empty()) s += "                float4 inputs:scale = " + scale + "\n";
            if (!bias.empty()) s += "                float4 inputs:bias = " + bias + "\n";
            s += std::string("                ") + output + "\n            }\n";
        };
        const auto& c = key.second;
        texture("BaseColor", color, "sRGB", "(" + num(c[0]) + ", " + num(c[1]) + ", " + num(c[2]) + ", 1)", "", "float3 outputs:rgb");
        texture("MetallicRoughness", mr, "raw", "", "", "float outputs:g\n                float outputs:b");
        if (m.normalMap)
            texture("Normal", file("normal", m.maps.normal), "raw", "(2, 2, 2, 1)", "(-1, -1, -1, 0)", "normal3f outputs:rgb");
        s += "        }\n";
    }
    s += "    }\n}\n";
    return out;
}

// USDZ: a zip with no compression, every member's data 64-byte aligned, the root layer first.
inline std::string writeUsdz(const UsdFiles& usd, const std::string& layerName = "asset.usda") {
    std::string out, central;
    std::vector<std::pair<std::string, const std::string*>> members{{layerName, &usd.layer}};
    for (auto& f : usd.files) members.push_back({f.first, &f.second});
    auto u16 = [](std::string& s, std::uint16_t x) { s += char(x & 0xFF); s += char(x >> 8); };
    auto u32 = [](std::string& s, std::uint32_t x) { for (int i = 0; i < 4; ++i) s += char((x >> (8*i)) & 0xFF); };
    for (auto& [path, data] : members) {
        const std::uint32_t crc = usdd::crc32(*data), offset = (std::uint32_t)out.size();
        // Pad the extra field so the data starts on a 64-byte boundary.
        const size_t head = 30 + path.size();
        size_t extra = (64 - (out.size() + head + 4) % 64) % 64 + 4;
        std::string local;
        u32(local, 0x04034b50); u16(local, 20); u16(local, 0); u16(local, 0); u16(local, 0); u16(local, 0x21);
        u32(local, crc); u32(local, (std::uint32_t)data->size()); u32(local, (std::uint32_t)data->size());
        u16(local, (std::uint16_t)path.size()); u16(local, (std::uint16_t)extra);
        local += path;
        u16(local, 0x1986); u16(local, (std::uint16_t)(extra - 4));   // padding block (id used by usdzip)
        local.append(extra - 4, '\0');
        out += local;
        require(out.size() % 64 == 0, "usdz alignment");
        out += *data;
        u32(central, 0x02014b50); u16(central, 20); u16(central, 20); u16(central, 0); u16(central, 0); u16(central, 0);
        u16(central, 0x21); u32(central, crc); u32(central, (std::uint32_t)data->size()); u32(central, (std::uint32_t)data->size());
        u16(central, (std::uint16_t)path.size()); u16(central, 0); u16(central, 0); u16(central, 0); u16(central, 0);
        u32(central, 0); u32(central, offset);
        central += path;
    }
    const std::uint32_t start = (std::uint32_t)out.size();
    out += central;
    u32(out, 0x06054b50); u16(out, 0); u16(out, 0); u16(out, (std::uint16_t)members.size()); u16(out, (std::uint16_t)members.size());
    u32(out, (std::uint32_t)central.size()); u32(out, start); u16(out, 0);
    return out;
}

}  // namespace aiverse::genesis::morph
