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
    auto degenerate = [](auto t) { return t[0] == t[1] || t[1] == t[2] || t[0] == t[2]; };
    // These passes are independent. Keep one flat table at a time instead of
    // retaining a set of triangles and a vector per directed edge through the fan pass.
    {
        std::vector<std::pair<std::array<int, 3>, int>> seen;
        seen.reserve(m.faces.size());
        for (int f = 0; f < (int)m.faces.size(); ++f) {
            auto t = m.faces[f];
            if (degenerate(t)) {
                ++r.degenerate;
                if (badFaces) badFaces->push_back(f);
                continue;
            }
            std::sort(t.begin(), t.end());
            seen.emplace_back(t, f);  // original index breaks ties, first face wins
        }
        std::sort(seen.begin(), seen.end());
        for (size_t i = 1; i < seen.size(); ++i)
            if (seen[i].first == seen[i-1].first) {
                ++r.duplicates;
                if (badFaces) badFaces->push_back(seen[i].second);
            }
    }
    {
        // Group opposite directions together. Negative indices encode the
        // reverse direction with bitwise complement, including face zero.
        std::vector<std::array<int, 3>> edges;
        edges.reserve(m.faces.size()*3);
        for (int f = 0; f < (int)m.faces.size(); ++f) {
            const auto t = m.faces[f];
            if (degenerate(t)) continue;
            for (int k = 0; k < 3; ++k) {
                int a = t[k], b = t[(k+1)%3];
                edges.push_back({std::min(a,b), std::max(a,b), a < b ? f : ~f});
            }
        }
        std::sort(edges.begin(), edges.end());
        auto inspect = [&](size_t begin, size_t end, size_t opposite) {
            if (begin == end) return;
            auto mark = [&] {
                if (badFaces) for (size_t i = begin; i < end; ++i) {
                    int f = edges[i][2];
                    badFaces->push_back(f < 0 ? ~f : f);
                }
            };
            if (end - begin > 1) { ++r.flipped; mark(); }
            if (!opposite) { ++r.open; mark(); }
            else if (opposite != 1 || end - begin != 1) ++r.nonmanifold;
        };
        for (size_t i = 0; i < edges.size();) {
            size_t end = i + 1;
            while (end < edges.size() && edges[end][0] == edges[i][0] && edges[end][1] == edges[i][1]) ++end;
            size_t mid = i;
            while (mid < end && edges[mid][2] < 0) ++mid;
            inspect(i, mid, end - mid);
            inspect(mid, end, mid - i);
            i = end;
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
        if (steps != e.size()) ++r.pinched;
    }
    return r;
}

} // namespace aiverse::genesis::morph
