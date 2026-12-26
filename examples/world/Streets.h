#pragma once
// Ways along the roads of a town (src/Nation.h), for those who walk (Dwellers.h) and for what carries loads (Haul.h). No renderer.
#include "../../src/Nation.h"
#include <cstddef>
#include <vector>

namespace genesis::world {
namespace nation=aiverse::genesis::nation;

/// The roads of a town as a tree from the hearth out.
class Streets {
public:
    using Point=nation::Point;
    void set(const nation::Town& t) { above_.assign(t.nodes.size(),-1); by_.assign(t.nodes.size(),-1); for (std::size_t i=0;i<t.roads.size();++i) { const auto& r=t.roads[i]; if (r.to>0 && r.to<int(t.nodes.size()) && above_[std::size_t(r.to)]<0) { above_[std::size_t(r.to)]=r.from; by_[std::size_t(r.to)]=int(i); } } }
    /// The middle of the roads from node to node, both ends too; `each` gets the road of every piece. Empty: no way.
    std::vector<Point> way(const nation::Town& town, int from, int to, std::vector<int>* each=nullptr) const {
        std::vector<Point> out; const int n=int(above_.size()); if (from<0 || to<0 || from>=n || to>=n || from==to) return out; std::vector<int> up{from}, down{to}; while (above_[std::size_t(up.back())]>=0 && up.size()<=above_.size()) up.push_back(above_[std::size_t(up.back())]); while (above_[std::size_t(down.back())]>=0 && down.size()<=above_.size()) down.push_back(above_[std::size_t(down.back())]);
        if (up.back()!=down.back()) return out; while (up.size()>1 && down.size()>1 && up[up.size()-2]==down[down.size()-2]) { up.pop_back(); down.pop_back(); }
        const auto add=[&](int child, bool away) { const int k=by_[std::size_t(child)]; const auto& w=town.roads[std::size_t(k)].way; const std::size_t m=w.size(); for (std::size_t i=out.empty() ? 0 : 1;i<m;++i) { out.push_back(away ? w[i] : w[m-1-i]); if (each) each->push_back(k); } };
        for (std::size_t i=0;i+1<up.size();++i) add(up[i],false); for (std::size_t i=down.size()-1;i-->0;) add(down[i],true); return out;
    }
    bool joined(int node) const { return node==0 || (node>0 && node<int(above_.size()) && above_[std::size_t(node)]>=0); }
private:
    std::vector<int> above_, by_;
};

} // namespace genesis::world
