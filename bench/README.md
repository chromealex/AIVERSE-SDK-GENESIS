delta.tgz lies over `world/` of gh-pages 779e9b2c (whole page of 833bab6d, landmarks left out):

    git archive 779e9b2c | tar x -C "$PAGE" && tar xzf delta.tgz -C "$PAGE/world"
    cd "$PAGE/world" && ln -s ../atlas ../craft ../solar ../places ../cities .

Serve `$PAGE/world`, then `node mac-shadows2.mjs PORT OUT chrome` and `webkit`.
