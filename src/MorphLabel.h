#pragma once
// Mesher output contract: labelled triangle mesh with join loops.
//
//   Plan --buildPlan--> Plan
//   Plan --Body--> implicit body (MorphSdf.h)
//   Body --meshBody--> PartMesh (this file): welded triangles, one part label per
//        face, one join loop per child part.
//   PartMesh --rig/uv/materials/glb--> GLB (to be ported, see docs/morph-runtime.md)
//
// Every stage after meshing reads only PartMesh and Plan.
#include "MorphRemesh.h"

namespace aiverse::genesis::morph {

struct PartJoin {
    int child = -1, parent = -1;  // indices into Plan::parts
    std::vector<int> loop;        // closed vertex loop between the two patches, in order
};

struct PartMesh {
    std::vector<Vec3> positions;              // welded, unique
    std::vector<std::array<int, 3>> faces;    // counter-clockwise seen from outside
    std::vector<int> faceParts;               // Plan::parts index per face
    std::vector<PartJoin> joins;                  // one per child part with a patch
    std::vector<std::string> issues;          // contract violations found while labelling
};

struct PartMeshOptions {
    SdfOptions sdf;
    MeshOptions mesh{.6};
    RemeshOptions remesh{.8};
    int remeshStages = 30;  // collapse, flip, relax, dihedral flips (no split)
};

namespace detail {
inline std::vector<std::array<int, 3>> faceNeighbours(const Mesh& m) {
    std::unordered_map<std::uint64_t, std::pair<int, int>> edges;
    std::vector<std::array<int, 3>> nb(m.faces.size(), {-1, -1, -1});
    for (int f = 0; f < (int)m.faces.size(); ++f)
        for (int k = 0; k < 3; ++k) {
            int a = m.faces[f][k], b = m.faces[f][(k+1)%3];
            auto key = edgeKey(std::min(a, b), std::max(a, b));
            auto it = edges.find(key);
            if (it == edges.end()) edges[key] = {f, k};
            else {
                nb[f][k] = it->second.first;
                nb[it->second.first][it->second.second] = f;
            }
        }
    return nb;
}
} // namespace detail

// Label faces by the part with the least unblended distance, then make every
// part one edge-connected patch and extract the child/parent join loops.
inline void labelSurface(const Plan& plan, const Body& body, PartMesh& s) {
    Mesh m{s.positions, s.faces, {}};
    auto nb = detail::faceNeighbours(m);
    size_t nf = s.faces.size();
    s.faceParts.assign(nf, -1);
    for (size_t f = 0; f < nf; ++f) {
        auto t = s.faces[f];
        Vec3 c = scale(add(add(s.positions[t[0]], s.positions[t[1]]), s.positions[t[2]]), 1./3);
        s.faceParts[f] = body.probe(c).owner;
    }
    int parts = (int)plan.parts.size();
    auto allowed = [&](int a, int b) {
        if (a == b) return true;
        return plan.parts[a].parent == b || plan.parts[b].parent == a ||
               (plan.parts[a].parent < 0 && plan.parts[b].parent < 0);
    };
    // Repeat: keep the largest component of each part; give stray components and
    // faces on forbidden borders to the neighbouring label they touch most.
    for (int round = 0; round < 8; ++round) {
        std::vector<int> comp(nf, -1);
        std::vector<int> size;
        std::vector<int> compPart;
        for (size_t f = 0; f < nf; ++f) {
            if (comp[f] >= 0) continue;
            int id = (int)size.size();
            size.push_back(0);
            compPart.push_back(s.faceParts[f]);
            std::vector<int> stack{(int)f};
            comp[f] = id;
            while (!stack.empty()) {
                int g = stack.back();
                stack.pop_back();
                ++size[id];
                for (int h : nb[g])
                    if (h >= 0 && comp[h] < 0 && s.faceParts[h] == s.faceParts[g]) comp[h] = id, stack.push_back(h);
            }
        }
        std::vector<int> best(parts, -1);
        for (int c = 0; c < (int)size.size(); ++c) {
            int p = compPart[c];
            if (p >= 0 && (best[p] < 0 || size[c] > size[best[p]])) best[p] = c;
        }
        int changed = 0;
        std::vector<int> next = s.faceParts;
        for (size_t f = 0; f < nf; ++f) {
            int p = s.faceParts[f];
            bool stray = p < 0 || best[p] != comp[f];
            bool forbidden = false;
            for (int h : nb[f])
                if (h >= 0 && !allowed(p, s.faceParts[h])) forbidden = true;
            if (!stray && !forbidden) continue;
            // Prefer the parent of p, then the most frequent allowed neighbour.
            std::map<int, int> votes;
            for (int h : nb[f]) votes[s.faceParts[h]]++;
            int pick = -1, score = -1;
            for (auto [q, n] : votes) {
                if (q == p) continue;
                int sc = n + (p >= 0 && plan.parts[p].parent == q ? 4 : 0);
                if (sc > score) score = sc, pick = q;
            }
            if (pick >= 0 && pick != p) {
                next[f] = pick;
                ++changed;
            }
        }
        s.faceParts.swap(next);
        if (!changed) break;
    }
    // PartJoin loops: border edges between a child and its parent, chained in order.
    s.joins.clear();
    std::vector<char> present(parts, 0);
    for (int p : s.faceParts)
        if (p >= 0) present[p] = 1;
    for (int c = 0; c < parts; ++c) {
        if (!present[c]) {
            s.issues.push_back("part " + plan.parts[c].id + " has no patch");
            continue;
        }
        int parent = plan.parts[c].parent;
        if (parent < 0) continue;
        std::unordered_map<int, int> nextVertex;  // directed along the child's boundary
        int edges = 0;
        for (size_t f = 0; f < nf; ++f) {
            if (s.faceParts[f] != c) continue;
            for (int k = 0; k < 3; ++k) {
                int h = nb[f][k];
                if (h < 0 || s.faceParts[h] == c) continue;
                if (s.faceParts[h] != parent) continue;
                int a = s.faces[f][k], b = s.faces[f][(k+1)%3];
                if (nextVertex.count(a)) s.issues.push_back("join " + plan.parts[c].id + " pinched");
                nextVertex[a] = b;
                ++edges;
            }
        }
        if (!edges) {
            s.issues.push_back("join " + plan.parts[c].id + " missing");
            continue;
        }
        PartJoin j{c, parent, {}};
        int start = nextVertex.begin()->first, v = start;
        do {
            j.loop.push_back(v);
            auto it = nextVertex.find(v);
            if (it == nextVertex.end()) break;
            v = it->second;
        } while (v != start && (int)j.loop.size() <= edges);
        if ((int)j.loop.size() != edges) s.issues.push_back("join " + plan.parts[c].id + " is not one loop");
        s.joins.push_back(std::move(j));
    }
    for (size_t f = 0; f < nf; ++f)
        for (int h : nb[f])
            if (h >= 0 && !allowed(s.faceParts[f], s.faceParts[h])) {
                s.issues.push_back("forbidden border " + plan.parts[s.faceParts[f]].id + "/" + plan.parts[s.faceParts[h]].id);
                f = nf;
                break;
            }
}

inline PartMesh meshBody(const Plan& plan, const Body& body, const PartMeshOptions& opt = {}) {
    Mesher mesher(body, opt.mesh);
    Mesh mesh = mesher.run();
    Remesher rm(body, mesh, opt.remesh);
    rm.stages = opt.remeshStages;
    mesh = rm.run();
    PartMesh s;
    s.positions = std::move(mesh.positions);
    s.faces = std::move(mesh.faces);
    labelSurface(plan, body, s);
    return s;
}

inline PartMesh meshPlan(const Plan& plan, const PartMeshOptions& opt = {}) {
    Body body(plan, opt.sdf);
    return meshBody(plan, body, opt);
}

} // namespace aiverse::genesis::morph
