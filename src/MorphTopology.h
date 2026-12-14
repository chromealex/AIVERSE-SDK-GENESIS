#pragma once
// Closed oriented 2-manifold checks and edge adjacency for triangle meshes.
#include "MorphMesher.h"

namespace aiverse::genesis::morph {

struct TopologyReport {
    int open = 0, nonmanifold = 0, flipped = 0, degenerate = 0, duplicates = 0, pinched = 0;
    bool ok() const { return !open && !nonmanifold && !flipped && !degenerate && !duplicates && !pinched; }
    std::string text() const {
        return "open=" + std::to_string(open) + " nonmanifold=" + std::to_string(nonmanifold) +
               " flipped=" + std::to_string(flipped) + " degenerate=" + std::to_string(degenerate) +
               " duplicates=" + std::to_string(duplicates) + " pinched=" + std::to_string(pinched);
    }
};

inline std::uint64_t edgeKey(int a, int b) { return (std::uint64_t)(std::uint32_t)a << 32 | (std::uint32_t)b; }

inline TopologyReport checkTopology(const Mesh& m, std::vector<int>* badFaces = nullptr) {
    TopologyReport r;
    std::unordered_map<std::uint64_t, std::vector<int>> directed;
    std::set<std::array<int, 3>> seen;
    for (int f = 0; f < (int)m.faces.size(); ++f) {
        auto t = m.faces[f];
        if (t[0] == t[1] || t[1] == t[2] || t[0] == t[2]) {
            ++r.degenerate;
            if (badFaces) badFaces->push_back(f);
            continue;
        }
        auto s = t;
        std::sort(s.begin(), s.end());
        if (!seen.insert(s).second) {
            ++r.duplicates;
            if (badFaces) badFaces->push_back(f);
        }
        for (int k = 0; k < 3; ++k) directed[edgeKey(t[k], t[(k+1)%3])].push_back(f);
    }
    for (auto& [k, fs] : directed) {
        int a = (int)(k >> 32), b = (int)(k & 0xffffffff);
        if (fs.size() > 1) {
            ++r.flipped;
            if (badFaces) badFaces->insert(badFaces->end(), fs.begin(), fs.end());
        }
        auto it = directed.find(edgeKey(b, a));
        if (it == directed.end()) {
            ++r.open;
            if (badFaces) badFaces->insert(badFaces->end(), fs.begin(), fs.end());
        } else if (it->second.size() != 1 || fs.size() != 1) {
            ++r.nonmanifold;
        }
    }
    // Vertex fans must be single disks.
    std::vector<std::vector<std::pair<int, int>>> fan(m.positions.size());
    for (int f = 0; f < (int)m.faces.size(); ++f) {
        auto t = m.faces[f];
        for (int k = 0; k < 3; ++k) fan[t[k]].push_back({t[(k+1)%3], t[(k+2)%3]});
    }
    for (size_t v = 0; v < fan.size(); ++v) {
        auto& e = fan[v];
        if (e.empty()) continue;
        std::unordered_map<int, int> next;
        for (auto [a, b] : e) next[a] = b;
        int start = e[0].first, cur = start;
        size_t steps = 0;
        do {
            auto it = next.find(cur);
            if (it == next.end()) break;
            cur = it->second;
            ++steps;
        } while (cur != start && steps <= e.size());
        if (steps != e.size()) {
            ++r.pinched;
            if (badFaces)
                for (int f = 0; f < (int)m.faces.size(); ++f) (void)f;
        }
    }
    return r;
}

} // namespace aiverse::genesis::morph
