# Damaged saves, network messages and world codes

A save can be cut short, a connection can drop half a message, another player can run a changed game.
None of that may crash the game, hang it or fill its memory. This page says what the SDK refuses, how
that is tested, and how to look for memory errors.

## What is refused

| Bytes | Where they enter | What happens |
|---|---|---|
| State of a world, a realm, a quest journal | `World::restore`, `Realm::restore`, `sync::Play::restore` | refused (`false`) when any number is impossible: not finite, further than 1000 km, an index past its list, a species, state or kind that does not exist, a clock from another age |
| Saved game | `save::File::read`, `File::load` ([saves.md](saves.md)) | refused with a reason by checksum, by structure and by the same impossible numbers; the running game stays as it was |
| Late join | `Lockstep::join`, `Rollback::join` | the same, and the world and the clock stay as they were before the call |
| Input or digest of a peer | `Lockstep::receive`, `Rollback::receive` | ignored when it is damaged, comes from an unknown peer or is over `sync::kMaxAhead` (4096) ticks ahead |
| Commands of a player | `World::command`, `Realm::act` | a command that points at nothing or carries a broken number is dropped, on every peer alike |
| Place of a player | `World::setPlayer` | kept within 1000 km; a number that is not finite becomes 0 |
| Frame of a link | `netplay::Link` | a frame over 64 MB closes the connection |
| Greeting of `genesis_wild` | `WildNet` | refused when the slot, the density of life or a name is out of range |
| World code `G1-…` | `studio/Catalog.h` | refused with a reason |

The limits live in one file, `src/Valid.h`. Every part of the state has `valid()`, and `restore()` asks it, `settle()` too, so saved games pass the same check.
**New state needs its line in `valid()`**: if you add a field to `io()` or `state()`, say there what values it may hold.

This keeps a game standing. It does not stop cheating: a changed client can still send a possible but unfair command.
The digests of lockstep only show that worlds went apart.

## The test

`tests/Hostile.cpp` (CTest `hostile_0`, `hostile_1`) writes real states and messages, damages them (cut, flipped
bits, awkward numbers such as NaN, -1 and the largest integer, pieces swapped) and hands them back. Bytes that
are taken must give a world that can be stepped, drawn, described and saved again. Damage comes from a seed, so
a failure repeats:

```sh
hostile0 400        # the daily run
hostile0 5000 17    # more damage, another seed
GENESIS_HOSTILE_TRACE=1 hostile0 400 3    # says each step, the last line is the one that fell
```

Without `valid()` the test falls within 400 rounds on each of six seeds tried.

## Memory errors

```sh
cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Release -DGENESIS_SANITIZE=ON
cmake --build build-asan --target hostile0 sync0 living0
```

builds with AddressSanitizer and UndefinedBehaviorSanitizer; the first error stops the test. GCC and Clang only.
The workflow [Sanitizers](../.github/workflows/sanitize.yml) does this in the cloud for the living world, saves,
multiplayer, bodies and world codes in both numeric modes, with 3000 rounds of damage. It is started by hand.

## Windows

[Platforms](../.github/workflows/platforms.yml) takes one platform or all, and only some tests when `targets` and `tests` are given. Three things break only on Windows:

- A string over 16 380 bytes in one piece. The test `long_strings` finds it on any system; end the literal at a
  line break and start the next one, the compiler joins them.
- Memory of the compiler. `examples/planet/Open.cpp` is compiled once for all the checks that open a planet
  (`planet_open`), and the heaviest files one at a time.
- Lists inside a list. A test that kept names in `static constexpr std::initializer_list<...> of[]={{...},{...}}` fell there; plain arrays are safe.

## iPhone

[iOS](../.github/workflows/ios.yml) (by hand) builds the living world for the simulator, runs its checks there and
compares what they write with macOS byte by byte; then it compiles and links the same checks for a real iPhone.
The SDK needs iOS 16.3 or newer (`std::to_chars` of numbers with a point).
It says nothing about the picture, touch, memory, heat or frame rate of a phone. That takes a device and an Apple
development team to sign the application.
