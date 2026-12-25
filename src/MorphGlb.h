#pragma once
// Morphospace GLB writer (port of morphospace/glb.py) with optional animation
// clips. Without clips the bytes equal glb.export of the same surface, skin
// and materials: JSON with sorted keys and Python float text, one shared
// vertex table, one primitive per material in face order.
#include "MorphMaterials.h"
#include "MorphRig.h"
#include <cstring>
#include <variant>

namespace aiverse::genesis::morph {

// Animation clip in the GLB frame: seconds, local translations and unit XYZW.
struct AnimClip {
    std::string name;
    std::vector<double> times;
    std::vector<std::pair<int, std::vector<Vec3>>> translations;  // bone, keys
    std::vector<std::pair<int, std::vector<Vec4>>> rotations;
    std::vector<std::pair<int, std::vector<Vec3>>> scales;  // bone, keys (eyes widen and narrow)
    // Blendshape weights by target name (GlbAsset::targets), one per key. Names the asset has no
    // target for are dropped; a target no track names stays at 0.
    std::vector<std::pair<std::string, std::vector<double>>> morphs;
};

// A blendshape (glTF morph target) on the surface's vertex table: offsets at weight 1.
struct MorphTarget {
    std::string name;
    std::vector<Vec3> positions;   // one per vertex, metres
    std::vector<Vec3> normals;     // one per vertex (empty: no normal offsets)
};

// A coarser level of detail: the same vertex table drawn with fewer materials (the fur shells of
// MorphFur.h drop out first). The engine switches below maxPixels of screen height (extras aiverseLods).
// Or a coarser index list over the same vertex table (MorphLod.h): indices (3 per face) with each
// face's material; `materials` is then ignored.
struct GlbLod {
    std::vector<int> materials;    // material indices kept
    double maxPixels = 0;
    std::vector<int> indices;      // non-empty: this level's own faces
    std::vector<int> faceMaterials;
};

namespace glbd {

struct Writer {
    std::string data;
    J::Arr views, accessors;
    // A float VEC3 accessor that is zero except at the rows listed (glTF sparse accessor, no base
    // view): blendshape offsets touch only the face.
    int sparse3(const std::vector<double>& values, bool bounds) {
        const size_t count = values.size()/3;
        std::vector<std::uint32_t> rows;
        std::vector<float> stored;
        double lo[3] = {0, 0, 0}, hi[3] = {0, 0, 0};
        for (size_t i = 0; i < count; ++i) {
            float f[3];
            bool any = false;
            for (int k = 0; k < 3; ++k) f[k] = (float)f32(values[3*i + k]), any |= f[k] != 0;
            if (!any) continue;
            rows.push_back((std::uint32_t)i);
            for (int k = 0; k < 3; ++k) stored.push_back(f[k]), lo[k] = std::min(lo[k], (double)f[k]), hi[k] = std::max(hi[k], (double)f[k]);
        }
        J acc;
        acc["componentType"] = 5126;
        acc["type"] = "VEC3";
        acc["count"] = count;
        if (bounds) acc["min"] = dbl({lo[0], lo[1], lo[2]}), acc["max"] = dbl({hi[0], hi[1], hi[2]});
        if (!rows.empty()) {
            auto view = [&](const void* p, size_t bytes) {
                pad();
                J v;
                v["buffer"] = 0;
                v["byteOffset"] = data.size();
                v["byteLength"] = bytes;
                data.append((const char*)p, bytes);
                views.push_back(v);
                return (int)views.size() - 1;
            };
            J sp, idx, val;
            sp["count"] = rows.size();
            idx["bufferView"] = view(rows.data(), rows.size()*4);
            idx["componentType"] = 5125;
            val["bufferView"] = view(stored.data(), stored.size()*4);
            sp["indices"] = idx;
            sp["values"] = val;
            acc["sparse"] = sp;
        }
        accessors.push_back(acc);
        return (int)accessors.size() - 1;
    }
    void pad() { data.append((4 - data.size() % 4) % 4, '\0'); }
    template <class T>
    void put(T x) {
        char b[sizeof(T)];
        std::memcpy(b, &x, sizeof(T));
        data.append(b, sizeof(T));
    }
    // rows of width doubles (stored as float32) or unsigned ints.
    int attribute(const std::vector<double>& values, int width, const char* kind, int component, int target = 0,
                  bool bounds = false) {
        pad();
        size_t start = data.size();
        size_t count = values.size()/width;
        std::vector<double> lo(width, INFINITY), hi(width, -INFINITY);
        for (size_t i = 0; i < values.size(); ++i) {
            double stored;
            if (component == 5126) {
                float f = (float)f32(values[i]);
                put(f);
                stored = f;
            } else if (component == 5123) {
                require(values[i] >= 0 && values[i] <= 65535, "uint16 range");
                put((std::uint16_t)values[i]);
                stored = values[i];
            } else {
                require(values[i] >= 0 && values[i] <= 4294967295., "uint32 range");
                put((std::uint32_t)values[i]);
                stored = values[i];
            }
            lo[i % width] = std::min(lo[i % width], stored);
            hi[i % width] = std::max(hi[i % width], stored);
        }
        J view;
        view["buffer"] = 0;
        view["byteOffset"] = start;
        view["byteLength"] = data.size() - start;
        if (target) view["target"] = target;
        J acc;
        acc["bufferView"] = views.size();
        acc["componentType"] = component;
        acc["type"] = kind;
        acc["count"] = count;
        if (bounds) {
            J::Arr mn, mx;
            for (int k = 0; k < width; ++k) {
                // Python keeps the unpacked type: ints for integer components.
                if (component == 5126) mn.emplace_back(lo[k]), mx.emplace_back(hi[k]);
                else mn.emplace_back((long long)lo[k]), mx.emplace_back((long long)hi[k]);
            }
            acc["min"] = J(mn);
            acc["max"] = J(mx);
        }
        views.push_back(view);
        accessors.push_back(acc);
        return (int)accessors.size() - 1;
    }
};

}  // namespace glbd

// Engine-facing additions (docs/export.md). Left default, the bytes stay those of glb.py.
//   names      node, bone, mesh, material and clip names (Blender, Unity, Unreal show them)
//   skinned    false: a static mesh, no skin, joints or clips (plants)
//   extras     glTF extras of the scene (metadata a game reads back)
struct GlbAsset {
    std::string name;                     // mesh and scene name; empty = no names at all
    std::vector<std::string> boneNames;   // one per skin bone when name is set
    std::string generator;                // asset.generator
    bool skinned = true;
    glbd::J extras;                       // empty object = none
    std::vector<MorphTarget> targets;     // blendshapes (MorphFace.h); empty = none
    std::vector<GlbLod> lods;             // finest first after the full mesh; empty = none
};

// glb.export (+ animations). Surface must carry UVs (unwrap), skin must be bound
// to the same vertex table. Clips address bones by skeleton index.
inline std::string writeGlb(const Surface& surface, const Skin& skin, const Materials& pbr,
                            const std::vector<AnimClip>& clips = {}, const GlbAsset& asset_ = {}) {
    using glbd::J;
    glbd::Writer w;
    const bool named = !asset_.name.empty();
    const bool skinned = asset_.skinned;
    require(skinned || clips.empty(), "static mesh with clips");
    require(!named || !skinned || asset_.boneNames.size() == skin.bones.size(), "bone names");
    const auto& bones = skin.bones;
    require(!skinned || (bones.size() >= 1 && bones.size() <= 65536), "bone count");
    J::Arr nodes;
    {
        J n;
        n["mesh"] = 0;
        if (skinned) n["skin"] = 0;
        if (named) n["name"] = asset_.name;
        nodes.push_back(n);
    }
    std::vector<double> matrices;
    for (size_t i = 0; skinned && i < bones.size(); ++i) {
        int parent = bones[i].parent;
        require(i == 0 ? parent == -1 : parent >= 0 && parent < (int)i, "parent order");
        if (i) {
            J& p = nodes[parent + 1];
            if (!p.has("children")) p["children"] = J(J::Arr{});
            p["children"].arr().emplace_back((long long)(i + 1));
        }
        J n;
        auto& t = bones[i].translation;
        n["translation"] = glbd::dbl({t[0], t[1], t[2]});
        if (named) n["name"] = asset_.boneNames[i];
        nodes.push_back(n);
        auto& p = bones[i].pivot;
        double m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, -p[0], -p[1], -p[2], 1};
        matrices.insert(matrices.end(), m, m + 16);
    }
    int bind = skinned ? w.attribute(matrices, 16, "MAT4", 5126) : -1;
    size_t count = surface.positions.size();
    require(count >= 3 && surface.normals.size() == count && surface.colors.size() == count &&
                (!skinned || (skin.joints.size() == count && skin.weights.size() == count)) && surface.uvs.size() == count,
            "attribute lengths");
    std::vector<double> pos, nor, col, jnt, wei, uv, tan;
    for (size_t i = 0; i < count; ++i) {
        for (int k = 0; k < 3; ++k) pos.push_back(surface.positions[i][k]), nor.push_back(surface.normals[i][k]);
        require(surface.colors[i][3] == 1, "opaque color");
        for (int k = 0; k < 4; ++k) {
            require(surface.colors[i][k] >= 0 && surface.colors[i][k] <= 1, "opaque color");
            col.push_back(surface.colors[i][k]);
            if (!skinned) continue;
            require(skin.joints[i][k] >= 0 && skin.joints[i][k] < (int)bones.size(), "joint index");
            jnt.push_back(skin.joints[i][k]);
            wei.push_back(skin.weights[i][k]);
        }
        uv.push_back(surface.uvs[i][0]);
        uv.push_back(surface.uvs[i][1]);
        if (!surface.tangents.empty())
            for (int k = 0; k < 4; ++k) tan.push_back(surface.tangents[i][k]);
    }
    J attrs;
    attrs["POSITION"] = w.attribute(pos, 3, "VEC3", 5126, 34962, true);
    attrs["NORMAL"] = w.attribute(nor, 3, "VEC3", 5126, 34962);
    attrs["COLOR_0"] = w.attribute(col, 4, "VEC4", 5126, 34962);
    if (skinned) {
        attrs["JOINTS_0"] = w.attribute(jnt, 4, "VEC4", 5123, 34962);
        attrs["WEIGHTS_0"] = w.attribute(wei, 4, "VEC4", 5126, 34962);
    }
    attrs["TEXCOORD_0"] = w.attribute(uv, 2, "VEC2", 5126, 34962);
    bool tangents = !surface.tangents.empty();
    if (tangents) attrs["TANGENT"] = w.attribute(tan, 4, "VEC4", 5126, 34962);
    require(pbr.faceMaterials.size() == surface.faceParts.size() && surface.indices.size() == 3*surface.faceParts.size(),
            "face provenance");
    std::vector<std::vector<int>> groups(pbr.materials.size());
    for (size_t f = 0; f < pbr.faceMaterials.size(); ++f) {
        int m = pbr.faceMaterials[f];
        require(m >= 0 && m < (int)groups.size(), "face material");
        groups[m].push_back((int)f);
    }
    for (auto& g : groups) require(!g.empty(), "empty material group");
    const auto& targets = asset_.targets;
    J::Arr targetRefs, targetNames, targetWeights;
    for (const auto& t : targets) {
        require(t.positions.size() == count && (t.normals.empty() || t.normals.size() == count), "morph target length");
        std::vector<double> d, n;
        for (size_t i = 0; i < count; ++i)
            for (int k = 0; k < 3; ++k) {
                d.push_back(t.positions[i][k]);
                if (!t.normals.empty()) n.push_back(t.normals[i][k]);
            }
        J ref;
        ref["POSITION"] = w.sparse3(d, true);
        if (!n.empty()) ref["NORMAL"] = w.sparse3(n, false);
        targetRefs.push_back(ref);
        targetNames.emplace_back(t.name);
        targetWeights.emplace_back(0.);
    }
    J::Arr primitives;
    for (size_t m = 0; m < groups.size(); ++m) {
        std::vector<double> idx;
        for (int f : groups[m])
            for (int j = 0; j < 3; ++j) idx.push_back(surface.indices[3*f + j]);
        J p;
        p["attributes"] = attrs;
        p["material"] = m;
        p["indices"] = w.attribute(idx, 1, "SCALAR", 5125, 34963);
        if (!targets.empty()) p["targets"] = J(targetRefs);
        primitives.push_back(p);
    }
    // Embedded textures, deduplicated by (semantic, bytes).
    J::Arr images, textures, materials;
    std::map<std::pair<std::string, std::string>, int> cache;
    auto texture = [&](const std::string& semantic, const std::string& blob) {
        auto key = std::make_pair(semantic, blob);
        auto it = cache.find(key);
        if (it == cache.end()) {
            it = cache.emplace(key, (int)textures.size()).first;
            w.pad();
            J image;
            image["bufferView"] = w.views.size();
            image["mimeType"] = "image/png";
            images.push_back(image);
            J view;
            view["buffer"] = 0;
            view["byteOffset"] = w.data.size();
            view["byteLength"] = blob.size();
            w.views.push_back(view);
            w.data += blob;
            J t;
            t["source"] = images.size() - 1;
            textures.push_back(t);
        }
        J ref;
        ref["index"] = it->second;
        return ref;
    };
    for (auto& m : pbr.materials) {
        require(m.normalMap == tangents, "normal map and tangent basis");
        J p;
        p["baseColorFactor"] = glbd::dbl({1., 1., 1., 1.});
        p["metallicFactor"] = 0.;
        p["roughnessFactor"] = m.roughness;
        p["baseColorTexture"] = texture("srgb", m.maps.baseColor);
        p["metallicRoughnessTexture"] = texture("mr", m.maps.metallicRoughness);
        J mat;
        if (named) mat["name"] = asset_.name + "_" + m.token;
        else if (!m.name.empty()) mat["name"] = m.name;
        mat["pbrMetallicRoughness"] = p;
        mat["alphaMode"] = m.alphaMode;
        if (m.alphaMode == "MASK") mat["alphaCutoff"] = m.alphaCutoff;
        if (m.doubleSided) mat["doubleSided"] = true;
        if (!std::get<J::Obj>(m.extras.v).empty()) mat["extras"] = m.extras;
        if (tangents) mat["normalTexture"] = texture("normal", m.maps.normal);
        materials.push_back(mat);
    }
    J::Arr animations;
    for (auto& clip : clips) {
        require(clip.times.size() >= 2 && clip.times[0] == 0, "animation times");
        for (size_t i = 1; i < clip.times.size(); ++i) require(f32(clip.times[i]) > f32(clip.times[i-1]), "animation times");
        int clock = w.attribute(clip.times, 1, "SCALAR", 5126, 0, true);
        J anim;
        anim["name"] = clip.name;
        J::Arr channels, samplers;
        auto channel = [&](int bone, const char* path, int output) {
            require(bone >= 0 && bone < (int)bones.size(), "animation target");
            J target;
            target["node"] = bone + 1;
            target["path"] = path;
            J c;
            c["sampler"] = samplers.size();
            c["target"] = target;
            channels.push_back(c);
            J s;
            s["input"] = clock;
            s["output"] = output;
            s["interpolation"] = "LINEAR";
            samplers.push_back(s);
        };
        for (auto& [bone, keys] : clip.translations) {
            require(keys.size() == clip.times.size(), "mismatched key count");
            std::vector<double> v;
            for (auto& k : keys) v.insert(v.end(), k.begin(), k.end());
            channel(bone, "translation", w.attribute(v, 3, "VEC3", 5126));
        }
        for (auto& [bone, keys] : clip.rotations) {
            require(keys.size() == clip.times.size(), "mismatched key count");
            std::vector<double> v;
            for (auto& k : keys) v.insert(v.end(), k.begin(), k.end());
            channel(bone, "rotation", w.attribute(v, 4, "VEC4", 5126));
        }
        for (auto& [bone, keys] : clip.scales) {
            require(keys.size() == clip.times.size(), "mismatched key count");
            std::vector<double> v;
            for (auto& k : keys) v.insert(v.end(), k.begin(), k.end());
            channel(bone, "scale", w.attribute(v, 3, "VEC3", 5126));
        }
        std::vector<const std::vector<double>*> tracks(targets.size(), nullptr);
        bool morphed = false;
        for (auto& [name, keys] : clip.morphs) {
            require(keys.size() == clip.times.size(), "mismatched key count");
            for (size_t t = 0; t < targets.size(); ++t)
                if (targets[t].name == name) tracks[t] = &keys, morphed = true;
        }
        if (morphed) {
            std::vector<double> v;
            for (size_t k = 0; k < clip.times.size(); ++k)
                for (auto* track : tracks) v.push_back(track ? (*track)[k] : 0.);
            J target;
            target["node"] = 0;
            target["path"] = "weights";
            J c;
            c["sampler"] = samplers.size();
            c["target"] = target;
            channels.push_back(c);
            J smp;
            smp["input"] = clock;
            smp["output"] = w.attribute(v, 1, "SCALAR", 5126);
            smp["interpolation"] = "LINEAR";
            samplers.push_back(smp);
        }
        require(!channels.empty(), "empty animation");
        anim["channels"] = J(channels);
        anim["samplers"] = J(samplers);
        animations.push_back(anim);
    }
    J doc;
    J asset;
    asset["version"] = "2.0";
    if (!asset_.generator.empty()) asset["generator"] = asset_.generator;
    doc["asset"] = asset;
    doc["scene"] = 0;
    J scene;
    scene["nodes"] = skinned ? J(J::Arr{J(0), J(1)}) : J(J::Arr{J(0)});
    if (named) scene["name"] = asset_.name;
    if (!std::get<J::Obj>(asset_.extras.v).empty()) scene["extras"] = asset_.extras;
    doc["scenes"] = J(J::Arr{scene});
    doc["nodes"] = J(nodes);
    if (skinned) {
        J skinJ;
        skinJ["skeleton"] = 1;
        J::Arr joints;
        for (size_t i = 1; i <= bones.size(); ++i) joints.emplace_back((long long)i);
        skinJ["joints"] = J(joints);
        skinJ["inverseBindMatrices"] = bind;
        if (named) skinJ["name"] = asset_.name + "_skeleton";
        doc["skins"] = J(J::Arr{skinJ});
    }
    doc["materials"] = J(materials);
    doc["images"] = J(images);
    doc["textures"] = J(textures);
    J mesh;
    if (named) mesh["name"] = asset_.name;
    mesh["primitives"] = J(primitives);
    J::Arr meshes;
    if (!targets.empty()) {
        mesh["weights"] = J(targetWeights);
        mesh["extras"]["targetNames"] = J(targetNames);
    }
    if (!asset_.lods.empty()) {
        J::Arr levels;
        double previous = INFINITY;
        for (size_t l = 0; l < asset_.lods.size(); ++l) {
            const auto& lod = asset_.lods[l];
            require(lod.maxPixels > 0 && lod.maxPixels < previous && (!lod.materials.empty() || !lod.indices.empty()), "LOD thresholds");
            previous = lod.maxPixels;
            J level;
            level["mesh"] = l + 1;
            level["maxPixels"] = lod.maxPixels;
            levels.push_back(level);
        }
        mesh["extras"]["aiverseLods"] = J(levels);
    }
    meshes.push_back(mesh);
    for (const auto& lod : asset_.lods) {
        J m;
        if (named) m["name"] = asset_.name + "_lod" + std::to_string(meshes.size());
        J::Arr prims;
        if (!lod.indices.empty()) {
            require(lod.indices.size() == 3*lod.faceMaterials.size(), "LOD faces");
            for (size_t mat = 0; mat < primitives.size(); ++mat) {
                std::vector<double> idx;
                for (size_t f = 0; f < lod.faceMaterials.size(); ++f)
                    if (lod.faceMaterials[f] == int(mat))
                        for (int j = 0; j < 3; ++j) {
                            const int v = lod.indices[3*f + size_t(j)];
                            require(v >= 0 && size_t(v) < count, "LOD index");
                            idx.push_back(v);
                        }
                if (idx.empty()) continue;
                J p = primitives[mat];
                p["indices"] = w.attribute(idx, 1, "SCALAR", 5125, 34963);
                prims.push_back(p);
            }
            require(!prims.empty(), "LOD without faces");
        } else
            for (int k : lod.materials) {
                require(k >= 0 && k < (int)primitives.size(), "LOD material");
                prims.push_back(primitives[size_t(k)]);
            }
        m["primitives"] = J(prims);
        if (!targets.empty()) {
            m["weights"] = J(targetWeights);
            m["extras"]["targetNames"] = J(targetNames);
        }
        meshes.push_back(m);
    }
    doc["meshes"] = J(meshes);
    if (!animations.empty()) doc["animations"] = J(animations);
    doc["accessors"] = J(w.accessors);
    doc["bufferViews"] = J(w.views);
    J buffer;
    buffer["byteLength"] = w.data.size();
    doc["buffers"] = J(J::Arr{buffer});
    std::string text;
    doc.dump(text);
    w.pad();  // glb.py records the unpadded buffer length
    text.append((4 - text.size() % 4) % 4, ' ');
    std::string out;
    auto u32 = [&](std::uint32_t x) {
        char b[4];
        std::memcpy(b, &x, 4);
        out.append(b, 4);
    };
    out += "glTF";
    u32(2);
    u32((std::uint32_t)(28 + text.size() + w.data.size()));
    u32((std::uint32_t)text.size());
    u32(0x4E4F534A);
    out += text;
    u32((std::uint32_t)w.data.size());
    u32(0x004E4942);
    out += w.data;
    return out;
}

}  // namespace aiverse::genesis::morph
