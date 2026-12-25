// The runner of the cloud asks for reduced motion; the film goes down to the ground only without it. --before of film_memory.mjs.
{ const ask = window.matchMedia; window.matchMedia = q => /prefers-reduced-motion/.test(q) ? { matches: false, media: q, addEventListener() {}, removeEventListener() {}, addListener() {}, removeListener() {} } : ask.call(window, q); }
