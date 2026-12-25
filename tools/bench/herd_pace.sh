#!/bin/sh
# Builds examples/world/herd_pace.cpp for this machine and runs it: what the animals cost the processor in one picture.
#   AIVERSE_ROOT=engine BUILD_ROOT=dir tools/bench/herd_pace.sh [--limit K] [COUNT ...]
# --limit 200 with 400 animals is the bound for a change to Herd.h, Fauna.h, Tread.h and the like: see "Время процессора" in docs/world-viewer.md.
set -eu
here=$(cd "$(dirname "$0")/../.." && pwd); : "${AIVERSE_ROOT:?the engine}" "${BUILD_ROOT:?a folder outside the checkout}"; e=$AIVERSE_ROOT/engine; o=$BUILD_ROOT/herd_pace; mkdir -p "$o"
flags="-O3 -DNDEBUG -ffunction-sections -fdata-sections"; inc="-I$AIVERSE_ROOT -I$here -I$here/src -I$e -I$e/libraries/include"
zstd=$(find "$AIVERSE_ROOT" -name zstddeclib.c -o -name zstd.c | head -1)
for f in render/Animation render/Model render/ModelGltf render/ImageDds render/ImageBlp render/TextureGen render/MacroNormal render/TextureCodec data/Json core/Fixed; do
  n=$o/$(basename $f).o; [ "$n" -nt "$e/$f.cpp" ] || ${CXX:-c++} -std=c++20 $flags $inc -c "$e/$f.cpp" -o "$n" & done
[ -f "$o/zstd.o" ] || ${CC:-cc} $flags -c "$zstd" -o "$o/zstd.o" &
${CXX:-c++} -std=c++20 $flags $inc -c "$here/examples/world/herd_pace.cpp" -o "$o/pace.o" & wait
case $(uname) in Darwin) gc=-Wl,-dead_strip;; *) gc=-Wl,--gc-sections;; esac
${CXX:-c++} $gc "$o"/*.o -o "$o/pace"
limit=; [ "${1:-}" = --limit ] && { limit="--limit $2"; shift 2; }
exec "$o/pace" $limit "$here/examples/world/fauna.json" earth "$here/examples/world/animals" ${@:-50 150 400}
#!/bin/sh
# Builds examples/world/herd_pace.cpp for this machine and runs it: what the animals cost the processor in one picture.
#   AIVERSE_ROOT=engine BUILD_ROOT=dir tools/bench/herd_pace.sh [--limit K] [--bare] [COUNT ...]
# First the animals of the Earth, then the woolly beasts of Lethe (genesis site, systems.json), one and nine of them from eight to forty metres off. Draws and triangles of fur have columns of their own; --bare: without fur.
# --limit 200 with 400 animals is the bound for a change to Herd.h, Fauna.h, Tread.h and the like: see "Время процессора" in docs/world-viewer.md.
set -eu
here=$(cd "$(dirname "$0")/../.." && pwd); : "${AIVERSE_ROOT:?the engine}" "${BUILD_ROOT:?a folder outside the checkout}"; e=$AIVERSE_ROOT/engine; o=$BUILD_ROOT/herd_pace; mkdir -p "$o"
flags="-O3 -DNDEBUG -ffunction-sections -fdata-sections"; inc="-I$AIVERSE_ROOT -I$here -I$here/src -I$e -I$e/libraries/include"
zstd=$(find "$AIVERSE_ROOT" -name zstddeclib.c -o -name zstd.c | head -1)
for f in render/Animation render/Model render/ModelGltf render/ImageDds render/ImageBlp render/TextureGen render/MacroNormal render/TextureCodec data/Json core/Fixed; do
  n=$o/$(basename $f).o; [ "$n" -nt "$e/$f.cpp" ] || ${CXX:-c++} -std=c++20 $flags $inc -c "$e/$f.cpp" -o "$n" & done
newer() { [ ! -f "$1" ] || [ -n "$(find "$here/src" "$here/examples/planet" "$here/examples/world/Made.h" "$here/examples/world/herd_pace_made.cpp" "$here/examples/world/herd_pace.h" \( -name '*.h' -o -name herd_pace_made.cpp -o -name Open.cpp \) -newer "$1" | head -1)" ]; }      # made beasts take a minute
if newer "$o/made.o"; then ${CXX:-c++} -std=c++20 -O1 -w -ffunction-sections -fdata-sections $inc -c "$here/examples/world/herd_pace_made.cpp" -o "$o/made.o" & fi
if newer "$o/open.o"; then ${CXX:-c++} -std=c++20 -O1 -w -ffunction-sections -fdata-sections $inc -c "$here/examples/planet/Open.cpp" -o "$o/open.o" & fi
[ -f "$o/zstd.o" ] || ${CC:-cc} $flags -c "$zstd" -o "$o/zstd.o" &
${CXX:-c++} -std=c++20 $flags $inc -c "$here/examples/world/herd_pace.cpp" -o "$o/pace.o" & wait
case $(uname) in Darwin) gc=-Wl,-dead_strip;; *) gc=-Wl,--gc-sections;; esac
${CXX:-c++} $gc "$o"/*.o -o "$o/pace"
own=; while :; do case ${1:-} in --limit) own="$own --limit $2"; shift 2;; --bare) own="$own --bare"; shift;; *) break;; esac; done
bad=0; "$o/pace" $own "$here/examples/world/fauna.json" earth "$here/examples/world/animals" ${@:-50 150 400} || bad=1
"$o/pace" $own --near "$here/examples/site/alien/systems.json" Lethe - 1 9 || bad=1
exit $bad
