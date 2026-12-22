// GPU-TWIN: exempt — host budget selection for the web player.
#pragma once
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

namespace lunar::flight {
// Touch devices share a few hundred megabytes between the browser, WASM and
// the GPU. They get their own mesh densities, atlas size and post chain.
// `?profile=phone` and `?profile=full` override the pointer check.
struct WebBudget {
    static bool phone() {
#ifdef __EMSCRIPTEN__
        static const bool value=EM_ASM_INT({
            const p=new URLSearchParams(location.search).get('profile');
            return p==='phone' || (p!=='full' && matchMedia('(pointer:coarse)').matches) ? 1 : 0;
        });
        return value;
#else
        return false;   // native regression checks
#endif
    }
    // Divide both sides of the orbital atlases. A phone frame resolves
    // about 0.7 texels of the half-size atlas per pixel at 650 km.
    static int atlasStep() { return phone() ? 2 : 1; }
};
}
