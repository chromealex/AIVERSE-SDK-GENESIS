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
    /// The model of a kind has come; kLook for each look: the model of its first look with one of its own is kind + kLook, and so on.
    static constexpr int kLook=1000;
    void model(int body, int code, int beast, double stride, double run=0, double runStride=0, bool lies=false, const Room* room=nullptr, bool guards=false, bool crawls=false) {
        const int kind=code%kLook, form=code/kLook-1; const auto i=bodies_.find(body); if (code<0 || i==bodies_.end() || std::size_t(kind)>=i->second.kinds.size()) return;
        for (auto* k:{&i->second.kinds[std::size_t(kind)],body==body_ ? &rules.kind(kind) : nullptr}) { if (!k) continue;
            const auto can=[&](auto& o) { o.beast=beast; if (stride>0) o.stride=stride; o.run=run; o.runStride=runStride; o.lies=lies; o.guards=guards; o.crawls=crawls; if (room && room->known) o.room=*room; }; if (form<0) can(*k); else if (std::size_t(form)<k->forms.size()) can(k->forms[std::size_t(form)]); }
    }
    /// Models in sight that were not asked for yet.
    std::vector<int> wishes() {
        std::vector<int> v; const auto ask=[&](int code) { if (std::find(wished_.begin(),wished_.end(),code)==wished_.end()) { wished_.push_back(code); v.push_back(code); } };
        for (int n:rules.present()) { const auto& k=rules.kind(n); if (k.beast<0) ask(n); for (std::size_t f=0;f<k.forms.size();++f) if (k.forms[f].own && k.forms[f].beast<0 && rules.worn(n,int(f))) ask(n+kLook*int(f+1)); } return v;
    }
    /// Models of all kinds near the eye, to be kept.
    template<class Keep> void keeps(const Keep& keep) { for (int n:rules.present()) { const auto& k=rules.kind(n); if (k.beast>=0) keep(k.beast); for (std::size_t f=0;f<k.forms.size();++f) if (k.forms[f].own && k.forms[f].beast>=0 && rules.worn(n,int(f))) keep(k.forms[f].beast); } }
    /// A model has been given back: it is asked for anew when somebody of it is near again.
    void gone(int beast) {
        const auto drop=[&](Fauna::Kind& k, int n, bool now) { if (k.beast==beast) { k.beast=-1; if (now) std::erase(wished_,n); } for (std::size_t f=0;f<k.forms.size();++f) if (k.forms[f].own && k.forms[f].beast==beast) { k.forms[f].beast=-1; if (now) std::erase(wished_,n+kLook*int(f+1)); } };
        for (auto& [body,own]:bodies_) for (std::size_t n=0;n<own.kinds.size();++n) drop(own.kinds[n],int(n),false);
        for (int n=0;n<rules.kinds();++n) drop(rules.kind(n),n,true);
    }
    /// The page could not keep what it was asked for: once more, when it is needed.
    void again(int body, int code) { if (body==body_) std::erase(wished_,code); }

    void wants(std::vector<Want>& w) override { if (body_>=0) for (const auto& a:rules.asks()) w.push_back({body_,a.tile,a.weight}); }
    void give(aiverse::gfx::Device&, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override { if (body==body_) rules.give(t,bytes,size); }

    Fauna rules;
private:
    struct Own { std::uint32_t seed=0; std::vector<Fauna::Kind> kinds; };
    std::map<int,Own> bodies_; std::vector<int> wished_; int body_=-1;
};

} // namespace genesis::world
