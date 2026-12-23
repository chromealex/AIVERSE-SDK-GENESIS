delta.tgz lies over `world/` of gh-pages de6c86d4 (whole page of bdc6c557, landmarks left out):

    git archive de6c86d4 world atlas craft solar | tar x -C "$PAGE" && tar xzf delta.tgz -C "$PAGE/world"
    cd "$PAGE/world" && ln -s ../atlas ../craft ../solar .

Serve `$PAGE/world`, then `node mac-shadows2.mjs PORT OUT chrome` and `webkit`.
