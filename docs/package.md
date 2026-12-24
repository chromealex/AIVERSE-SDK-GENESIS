# The light SDK

The repository holds the SDK and also the site with its scene, models and pictures: about 2 GB, most of it not for
commercial use. A game needs only the SDK: 6 MB, every file under Apache-2.0, so a game made with it may be sold.
What is in it says one list, [tools/package/sdk.txt](../tools/package/sdk.txt):

| In | Out |
|---|---|
| `src/` (the plugin and the C++ headers), without the beasts of films, and `cmake/` ([build ids](saves.md#build-ids)) | the site, the common scene, their models, sounds and data |
| `templates/planet-game`, the examples `game`, `terraformer`, `tutorials`, `netplay`, the open headers of `examples/scene` | the demo scenes, Studio plugin, Python tools, research and papers |
| the guides of the systems a game uses, `NOTICE`, the licence | pictures of the guides: they open from GitHub |

The engine is not in it: take [AIVERSE](https://github.com/chromealex/AIVERSE) at the commit that
`engineRevision` in [src/Api.h](../src/Api.h) names.

## Get it with git

In the folder of your game (git 2.35 or newer):

```sh
git clone --depth 1 --filter=blob:none --no-checkout https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
git -C plugins/genesis show HEAD:tools/package/sdk.txt | git -C plugins/genesis sparse-checkout set --no-cone --stdin
git -C plugins/genesis checkout
```

Git then downloads only the files of the list. To start a new game from the template, follow
[its page](../templates/planet-game/README.md). To go to the newest SDK:

```sh
git -C plugins/genesis fetch --depth 1 origin main
git -C plugins/genesis show FETCH_HEAD:tools/package/sdk.txt | git -C plugins/genesis sparse-checkout set --no-cone --stdin
git -C plugins/genesis checkout --detach FETCH_HEAD
```

Write down `git -C plugins/genesis rev-parse HEAD`: with this commit in place of `main` everyone in the team gets the same SDK.
The engine commit may change with it.

## Get it as a zip

There is no ready zip to download yet. Whoever has the SDK's repository packs one:

```sh
python3 tools/package/pack.py --out genesis-sdk.zip        # --rev <commit> for another commit
```

Unpack it into `plugins/` of the game: it holds one folder, `genesis`. `PACKAGE.txt` in it names the commit of the SDK and of
the engine. The zip is made from committed files, and the same commit gives the same zip. It needs the full
repository, for it reads the licence of each file.

## Change what is in it

Edit `tools/package/sdk.txt`. The test `sdk_package` fails when a file of the package is not under Apache-2.0
([LICENSE.map](../LICENSE.map)), includes a header that stayed out, has a dead link, or when the package grows over
15 MB. It checks the last commit, so commit first.
