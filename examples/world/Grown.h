#pragma once
// Bodies that grew and were chosen (src/Descent.h), as the scene takes them: the same .glb and the same three pictures as those of Made.h, so that Fauna.h cannot tell
// them from kinds with files of their own. Nothing here knows a plan of a body: skin, eyes, mouth, cover and movements come from the rods and muscles (src/Integument.h).
#include "Made.h"
#include "../../src/IntegumentSkin.h"
#include "../../src/IntegumentSoma.h"

namespace genesis::world::made {
namespace G=aiverse::genesis::integument;

/// One grown animal whole; size: of its pictures, 512 on a phone.
inline Whole grown(const G::Form& form, int size) { Whole o; auto m=G::make(form,size<=512 ? 1 : 1.5); o.skin=G::paint(m,form,size); o.glb=C::glb(m.body); return o; }
inline Whole grown(const aiverse::genesis::soma::Body& body, const aiverse::genesis::locomotion::World& world, int size) { return grown(G::form(body,world),size); }

} // namespace genesis::world::made
