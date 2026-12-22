#pragma once
// The fauna of a planet as a layer of the world viewer: asks the workers about places, keeps the kinds of every body of the page and
// tells the page which models are needed. Herd.h draws.
#include "FaunaTable.h"
#include "Layer.h"
#include <map>

namespace genesis::world {

class FaunaLayer final : public Layer {
public:
    const char* name() const override { return "fauna"; }
    void kinds(int body, std::uint32_t seed, std::vector<Fauna::Kind> k) { if (body==body_) body_=-1; bodies_[body]={seed,std::move(k)}; }
    bool has(int body) const { return bodies_.contains(body); }
    int body() const { return body_; }
    /// Makes a body the one whose animals live now.
    void turnTo(int body, double radius) { if (body==body_) return; body_=body; const auto& b=bodies_.at(body); rules.set(radius,b.seed,b.kinds); wished_.clear(); }
    /// The model of a kind has come.
    void model(int body, int kind, int beast, double stride) {
        const auto i=bodies_.find(body); if (i==bodies_.end() || std::size_t(kind)>=i->second.kinds.size()) return;
        for (auto* k:{&i->second.kinds[std::size_t(kind)],body==body_ ? &rules.kind(kind) : nullptr}) if (k) { k->beast=beast; if (stride>0) k->stride=stride; }
    }
    /// Kinds in sight whose models were not asked for yet.
    std::vector<int> wishes() { std::vector<int> v; for (int k:rules.present()) if (rules.kind(k).beast<0 && std::find(wished_.begin(),wished_.end(),k)==wished_.end()) { wished_.push_back(k); v.push_back(k); } return v; }

    void wants(std::vector<Want>& w) override { for (const auto& a:rules.asks()) w.push_back({body_,a.tile,a.weight}); }
    void give(aiverse::gfx::Device&, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override { if (body==body_) rules.give(t,bytes,size); }

    Fauna rules;
private:
    struct Own { std::uint32_t seed=0; std::vector<Fauna::Kind> kinds; };
    std::map<int,Own> bodies_; std::vector<int> wished_; int body_=-1;
};

} // namespace genesis::world
