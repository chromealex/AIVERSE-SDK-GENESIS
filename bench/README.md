delta.tgz lies over `world/` of gh-pages 40a3fffc (whole page of d443af5a, landmarks left out):

    git archive 40a3fffc | tar x -C "$PAGE" && tar xzf delta.tgz -C "$PAGE/world"
    cd "$PAGE/world" && ln -s ../atlas ../craft ../solar ../places ../cities .

Serve `$PAGE/world`, then `node mac-shadows2.mjs PORT OUT chrome` and `webkit`.
