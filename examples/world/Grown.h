#pragma once
// A plant of src/FloraGrow.h as the forest takes it: the bytes of a model and four pictures. For the worker that grows them and for the checks.
#include "../../src/FloraFile.h"
#include "../../src/FloraGrow.h"
#include "../planet/Herbs.h"
#include <memory>

namespace genesis::world {
struct Grown {
    std::string bin; aiverse::genesis::flora::Skin leaves, rind;
    /// Parts: 0 the model, 1 and 2 colour and relief of the leaves, 3 and 4 those of the rind.
    static constexpr int kParts=5;
    const aiverse::genesis::flora::Image& picture(int part) const { return part==1 ? leaves.colour : part==2 ? leaves.relief : part==3 ? rind.colour : rind.relief; }
    const std::uint8_t* part(int k) const { return k ? picture(k).px.data() : reinterpret_cast<const std::uint8_t*>(bin.data()); }
    int size(int k) const { return int(k ? picture(k).px.size() : bin.size()); }
    int side(int k) const { return k ? picture(k).w : 0; }
};
/// Pixels for the atlas of a plant: what stands on the floor is never seen as large as a tree. most: 1024, on a phone 512.
inline int sideOf(double tallM, int most) { return tallM<1.3 ? most/2 : most; }
/// side: pixels of the atlas; the rind has half. variants: individuals.
inline std::unique_ptr<Grown> grown(aiverse::genesis::flora::Model m) {
    auto o=std::make_unique<Grown>(); o->bin=aiverse::genesis::flora::file(m); o->leaves=std::move(m.leaves); o->rind=std::move(m.rind); return o;
}
inline std::unique_ptr<Grown> grown(const aiverse::genesis::flora::Genome& g, int side, int variants) { return grown(aiverse::genesis::flora::grow(g,side,variants)); }
/// Plant `number` of the list of a planet (planet/Herbs.h), chosen by it or out of the herbarium; null: there is none. most: as sideOf().
inline std::unique_ptr<Grown> grown(const planet::Json& j, int number, int most, int variants) {
    const auto n=std::size_t(number); if (number<0) return nullptr; if (const auto own=planet::sown(j);!own.empty()) return n<own.size() ? grown(own[n].model(sideOf(own[n].as.tallM,most),variants)) : nullptr;
    const auto all=planet::herbs(j); return n<all.size() ? grown(all[n].genome,sideOf(all[n].tallM,most),variants) : nullptr;
}
/// Names of its four pictures, as ForestModel wants them.
inline std::string pictureOf(const std::string& model, int part) { static constexpr const char* k[]={"","-leaves","-relief","-rind","-ridges"}; return model+k[part]; }
} // namespace genesis::world
