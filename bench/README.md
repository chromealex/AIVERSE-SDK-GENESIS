delta.tgz lies over `world/` of gh-pages 738b49a7 (whole page of 0993f611, landmarks left out):

    git archive 738b49a7 | tar x -C "$PAGE" && tar xzf delta.tgz -C "$PAGE/world"
    cd "$PAGE/world" && ln -s ../atlas ../craft ../solar ../places ../cities .

Serve `$PAGE/world`, then `node mac-shadows2.mjs PORT OUT chrome` and `webkit`.
