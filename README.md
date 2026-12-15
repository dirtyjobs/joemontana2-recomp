# Joe Montana II Sports Talk Football — static recompilation

<p align="center">
  <img src="assets/boxart.png" alt="Joe Montana II Sports Talk Football" width="260">
</p>

A native port of the 1991 Sega Genesis / Mega Drive game **Joe Montana II Sports Talk Football**
(Sega, 1991; US, `GM MK-1209 -00`), built on the
[Genesis Recomp](https://github.com/mstan/segagenesisrecomp) framework. The game's own 68000 code is
translated to C at build time and compiled, so it runs without an emulator.

**Status: playable.** Boots, shows the title and attract mode, and plays through GAME SELECT, kickoff,
play-calling, the snap and the play itself, with the announcer talking. On the tested routes 100% of
the 68000's instructions execute as compiled native code (0 interpreted, 0 dispatch misses, 0 floor
runs), and the Z80 sound CPU is 99.98% native (its only interpreted instructions are 7 PCs during the
boot upload). Music, the announcer and sound effects have been checked by ear in play.

Not affiliated with the rights holders. No game files are included.

## Play

Download the AppImage from [Releases](https://github.com/dirtyjobs/joemontana2-recomp/releases):

```sh
chmod +x JMSTF2Recomp-linux-x86_64-v0.1.0.AppImage
./JMSTF2Recomp-linux-x86_64-v0.1.0.AppImage
```

The launcher asks for your own cartridge dump on first run (US `.bin`/`.gen`, 1 MB) and remembers it;
you can also pass it directly: `./JMSTF2Recomp-linux-x86_64-v0.1.0.AppImage /path/to/jm2.bin`.

Runs on Ubuntu 22.04+, Debian 12+, Fedora 36+, Mint 21+ (glibc 2.35 or newer).

Controllers are detected automatically (an Xbox 360 controller and a wireless Steam Controller both
work). Keyboard player 1: arrows for the d-pad, `Z` A, `X` B, `C` C, `A` X, `S` Y, `D` Z, `Return`
start, `Backspace` mode. `Esc` quits, `F11` or `Alt+Enter` toggles fullscreen, `Shift+F1`–`F9` saves a
state, hold `F1`–`F9` to load one, `F12` takes a screenshot.

## Screenshots

<p align="center">
  <img src="assets/shot-title.png" alt="Title screen" width="48%">
  <img src="assets/shot-game-select.png" alt="Game Select screen" width="48%">
</p>
<p align="center">
  <img src="assets/shot-play-call.png" alt="Play-calling screen" width="48%">
  <img src="assets/shot-in-game.png" alt="Lined up on the field" width="48%">
</p>

## What is and isn't included

The download contains the recompiled game code and the runtime. It does not contain the cartridge —
the game data is read from your own dump. That is why you need the game, and why no ROM, generated C
or assets extracted from the ROM live in this repository.

The port is matched to this exact dump:

| Field | Value |
|---|---|
| Header name | `JOE MONTANA II SPORTS TALK FOOTBALL` |
| Serial | `GM MK-1209 -00` |
| Copyright / region | `(C)SEGA 1991.SEP`, region `U` (NTSC) |
| Size | 1048576 bytes (1 MB) |
| SHA-1 | `3925623fafb79a7e8467e9b6fe70361c147cbfd3` |
| SHA-256 | `b3bf7888a336d182ad8b6ead5127e05103dac468d20a3e6f06ee0c1aaeb09eed` |
| CRC32 | `F2363A4A` |

## Known issues

- Only the first exhibition game has been played: kickoff, play-calling, snapping and a handful of
  downs, plus the menus and attract mode. A full game, season, dream-team and two-player modes are
  untested.
- The game has no widescreen mode; it runs at its original 320×224 (window 640×448).

## Repository layout

- `game/` — the title's config for the recompiler: `game.toml`, validated function discovery lists
  and the code-address oracle, the Z80 sound catalog, and two small title-side C shims
  (`jm2_spec.c` GameSpec, `jm2_runtime.c` STOP yield shim).
- `patches/` — seven numbered framework patches this title needs (see below).
- `tests/` — scripted controller routes (`--input-script`) used as regression tests: title menu,
  start game, snap the ball, let the play run.
- `assets/` — cover art and screenshots. `boxart.tga` is also the cover `title.json` points at.

## Building

Only needed to modify the project or reproduce the release. You need your own dump at
`game/jm2.bin`.

```sh
git clone --recurse-submodules <this repo>
cd JMSTF2Recomp

# 1. apply the seven framework patches to the pinned framework submodule
for p in 0001 0002 0003 0005 0006; do
  git -C segagenesisrecomp apply "$PWD/patches/${p}-"*.patch
done
for p in 0004 0007; do
  git -C segagenesisrecomp/external/m68k-recomp-core apply "$PWD/patches/${p}-"*.patch
done

# 2. build the recompiler once
cmake -S segagenesisrecomp/recompiler -B build/recompiler -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/recompiler --parallel

# 3. generate the title's native C from your own dump (inspect it)
build/recompiler/GenesisRecomp game/jm2.bin \
  --game game/game.toml --output-dir generated

# 4. build the runner (needs SDL2 development files; the generated C is
#    regenerated inside the build tree, nothing is copied into the source tree)
cmake -S . -B build/jm2 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DGENESIS_BUILD_ROM_jm2="$PWD/game/jm2.bin" \
  -DCMAKE_PREFIX_PATH=<sdl2-prefix> -DSDL2_DIR=<sdl2-prefix>/lib64/cmake/SDL2
cmake --build build/jm2 --parallel

# 5. run it
build/jm2/bin/JMSTF2Recomp game/jm2.bin
```

On a distro without SDL2 development packages, the framework's own `external/SDL2` submodule can be
built into a local prefix and passed with `-DCMAKE_PREFIX_PATH` / `-DSDL2_DIR` (drop the two `SDL`
flags if system SDL2 is installed).

Generated C is written to `generated/` and the build tree, both ignored by git. It is never
hand-edited — fix the analysis or the runtime and regenerate.

Headless run of one regression route (no display needed; `--hash-frames 60` prints a frame hash
every 60 ticks):

```sh
cd build/jm2/bin
GENESIS_NO_LAUNCHER=1 SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=software \
SDL_AUDIODRIVER=dummy ./JMSTF2Recomp ../../../game/jm2.bin --no-launcher \
  --input-script ../../../tests/play-snap.input --hash-frames 60 --max-frames 6000
```

It ends with `[NATIVE-SHARE] processor=M68000 ... native_percent=100.000000`.

## Local framework patches

The pinned `segagenesisrecomp` submodule is upstream at `78c70e3`; the title's framework changes live
as numbered patches in `patches/` and are applied before building:

- `0001-vdp-vsram-address-mask.patch` — VSRAM word index is masked to 6 bits (the VDP decodes only
  A6..A1). This cartridge writes VSRAM through command address `$6000` for its 8-pixel vertical
  scroll; without the mask those writes are dropped and the screen renders 8 rows low.
- `0002-game-config-guest-stack-rts.patch`, `0004-codegen-guest-stack-rts.patch` — `[game]
  guest_stack_rts`: listed RTS sites pop the guest return PC off a switched guest stack and
  tail-dispatch it instead of returning in C (the sound coroutine resume RTS `$401C` and the
  script dispatcher RTS `$41BC`).
- `0003-glue-push-return-canonical-a7.patch` — `recomp_push_return` canonicalizes a sign-extended A7
  to 24 bits before its initial-SSP clamp, so the coroutine stack is not reset to the main SSP.
- `0005-game-config-guest-stack-mode.patch`, `0006-glue-guest-stack-mode.patch`,
  `0007-codegen-guest-stack-mode.patch` — flat guest-stack dispatch mode for the sound-script VM
  region `$3F54..$4DBC` (`[game] guest_stack_region`, `guest_stack_on`, `guest_stack_clear`):
  inside the region every `jsr`/`bsr` pushes its return address and tail-dispatches, and every
  `rts` pops the guest PC and tail-dispatches, so the VBlank sound task's coroutine frames survive
  a Z80 publish. With `GENESIS_GS_DEBUG=1` the generator traces the pops and computed-call targets.

The Z80 sound driver is statically recompiled too (`game/z80.json`): the 68K upload at `$001E3C`
copies ROM `$1EC0..$3EC0` into Z80 RAM `$0000`, so the driver is one raw slice of the cartridge.

## Licence

MIT for the project files — see `LICENSE`.

`segagenesisrecomp/` is PolyForm Noncommercial 1.0.0, and `patches/` are diffs against it, so both
are noncommercial only. The game and its cover art belong to their rights holders.
