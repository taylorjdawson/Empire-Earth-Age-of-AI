# Age of AI native module layout

AI `69c87c83` on `f632aa9f` with engine `57d8967f`. No engine changes.
Use a disposable build and private writable data copy for each trial.
Leave the classic install, launcher, player data and configuration alone.

## Package

The POSIX build still runs the full macOS IR check before linking.
`--check` stops before either link or packaging. On a normal build the
raw module copy now stays outside the loader's search path. The checked
runtime package goes to `game/mods/Age of AI` on both direct and shell
builds. Compiler and linker diagnostics remain under
`game/native/openee64`. A prior raw `game/mods/openee64/mod.ini` would
give the game the same mod ID twice. Use a clean build output or move
that stale raw folder outside `mods` before building. The build output is
replaceable. Keep local changes and logs in a separate trial copy.

The package has 23 files. It includes the native module, `mod.ini`,
`Strings/0409.txt`, generated settings for the Mods page in `config.ini`
and the remaining settings in `ageofai/ageofai.ini`. The latter sits
beside `setup.eeai`, `texfix.eeai`, `language.eeai`, the personalities,
their four shared scripts, notices and licenses. The package takes the
listed files from the AI source tree and omits arbitrary build files.
The module remains off by default.

## Run the offline checks

Set `PY` to the workspace interpreter and `OPENEE64` to the engine
checkout. From the AI checkout run

```sh
export PY OPENEE64 OPENEE64_TARGET=macos-arm64
"$PY" -IB tests/module_layout.py -v
sh -n scripts/build/openee64.sh
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

All seven fixture tests and the shell and source checks passed. The test
reads the paired engine's module metadata with its build helper and uses
synthetic program markers without executing any module. Cases cover
macOS and Linux suffixes, both editions, option separation, missing and
oversized scripts, wrong IDs and program markers, partial builds,
stale folders, output reuse, symlinks and the native 260-byte path limit.
There were 169 startup options and 11 synced files totaling 188,764 bytes
with a 33,156-byte maximum. Both INI files also matched the existing
generator's CRLF output byte for byte. Under unittest the existing
`settings_read.py` emitted ResourceWarning for file reads. Its generator
was left unchanged.

## Integration commands for the game slot owner

After the combined host build, run the strict module build once. The
wrapper regenerates bindings. The direct equivalent after regeneration
is `"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2`.

```sh
export PY OPENEE64 OPENEE64_TARGET=macos-arm64
JOBS=2 sh scripts/build/openee64.sh || exit 1
GAME="$OPENEE64/build/xbuild/$OPENEE64_TARGET/game"
```

Set `DATA` to a short absolute path to a fresh converted EE data copy
without mods and `OUT` to a new or empty output directory. Stage only
the current build's paired AoC folder and the candidate. For a trial
where the private data copy already has that AoC folder, skip the first
three lines.

```sh
mkdir -p "$DATA/Mods" || exit 1
test ! -e "$DATA/Mods/Art of Conquest" || exit 1
cp -R "$GAME/mods/Art of Conquest" "$DATA/Mods/" || exit 1
"$PY" -IB scripts/build/openee64_layout.py "$GAME/mods/Age of AI" \
    --data "$DATA" --out "$OUT" --aoc --pt-rate 20 || exit 1
```

The opt-in trial writes `OUT/config.ini` with `Art of Conquest = 1` then
`Age of AI = 1` in `[Mods]`. The order follows
`EEModManager::ApplyLoadOrder` and `EEModLinkOverrides`. When both
override a method, Age of AI runs first and its next slot reaches AoC.
AoC's next slot reaches the host. For base EE use another fresh copy
without AoC and omit `--aoc`. The harness reads the staged config via
`EE_CONFIG`. Passing `--pt-rate` to the harness overwrites that file
and loses the mod selection. Specify it only when staging.

For the private macOS trial point EXE at the copied, signed executable.
Use a fresh home and temporary directory and clear inherited EE_ flags.
Set both HOME and CFFIXED_USER_HOME to the fresh home. Enable Skip Intro
Movies and set Full Screen to zero in the staged config's Game section.
Reserve #5 and verify no other game is running. Disable screenshots.

```sh
cd "$OPENEE64" || exit 1
"$PY" -IB -c 'import sys
sys.path.insert(0, "tools/harness")
import posix_game as g
g.Game.capture = lambda *args: None
sys.exit(g.main())' --exe "$EXE" --data "$DATA" --out "$OUT" \
    --exercise ai-game --seed 106 --ai-players 2 --lockstep --sync \
    --play-seconds 44 --map-type Continental --map-size Small \
    --difficulty Easy --game-speed 'Very Fast' --capture-every 0
```

Inspect the private `Mods/mods.log` for both native start messages in
order, no dropped mod or missing file, and the AI log under
`Mods/Age of AI/ageofai` for loaded settings and personalities.
Check tick progress, map-size labels, AI orders and a fresh save/reload.
The marker check does not establish binary compatibility, signing,
successful startup or actual override dispatch. The integrated trial on engine
`8d58aaa4` caught a missing spaceship callback in AI `af162393`. The
installer dropped its fourth argument. AI `42f1221e` registers it without
clearing the three speed callbacks and logs zero for the unused stock
slots. Its fresh trial passed with both computers active, 12 economy
heartbeats each and 923 ticks of sampled progress. The harness terminates
its own process at the end. Clean shutdown and multiplayer remain open.

## Read a completed private trial

From the AI checkout, with the same `GAME`, `DATA` and `OUT` as above,
run the offline checker after the process exits and before rebuilding.

```sh
"$PY" -IB scripts/test/openee64_trial.py --game "$GAME" --data "$DATA" --out "$OUT"
```

Exit zero requires the documented AoC-first macOS configuration and
20 PT/s (pass `--pt-rate N` here if staged at another rate). Both
activation and native start records must appear in order. Every logged
override must match the build's `native/Mod` and `native/openee64`
`EEModOverrides.cpp` tables exactly once, with the expected overlap.
Keep those build records locally. A later NOT RUNNING entry fails the
check. Only aggregate counts and a fixed failure category are printed.

The test expects the documented `ai-game` lobby, one local human and two
computer players. It checks `summary.json` and `samples.json` for a pass,
nondecreasing ticks and game time with a positive net advance. It requires
one fresh AI session within the harness's default startup window and
one game. For each computer it checks the `cp_update_own` takeover line
and a complete `rm_tick` heartbeat during the sampled game-time interval.
The heartbeat is written every ten **game** seconds. Give the trial
enough time to observe both after the first sample. A short trial,
rotated log or reused profile can give insufficient evidence. A pass
does not prove individual orders, strategy quality, binary identity,
multiplayer parity or clean shutdown.

`"$PY" -IB tests/module_trial.py` passed 31 synthetic cases using the host
override-table writer. Cases include an omitted or duplicate override,
a contradictory chain, reversed load order, stale sessions, missing or
partial heartbeats, wrong slots, nonadvancing ticks, failed spaceship
registration and nonzero values in unused stock columns.
