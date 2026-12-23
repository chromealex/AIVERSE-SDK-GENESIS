delta.tgz lies over `world/` of gh-pages ee517e01 (whole page of 98913e31, landmarks left out):

    git archive ee517e01 | tar x -C "$PAGE" && tar xzf delta.tgz -C "$PAGE/world"
    cd "$PAGE/world" && ln -s ../atlas ../craft ../solar ../places ../cities .

Serve `$PAGE/world`, then `node mac-shadows2.mjs PORT OUT chrome` and `webkit`.
