delta.tgz lies over `world/` of gh-pages da094127 (whole page of ab425b0c, landmarks, animals left out):

    git archive da094127 | tar x -C "$PAGE" && tar xzf delta.tgz -C "$PAGE/world"
    cd "$PAGE/world" && ln -s ../atlas ../craft ../solar ../places ../cities .

Serve `$PAGE/world`, then `node mac-shadows2.mjs PORT OUT chrome` and `webkit`.
