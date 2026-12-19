# Native map streams, data order and box selection

[OpenEE64 #7](https://github.com/taylorjdawson/OpenEE64/issues/7) on
`codex/a2-map-persistence`. AI `dfcf1b75defbc1d0b3811b30126c8e285c557684`
uses the five simulation entries in engine
`f96307550b457e4eb92d97ed6d7c2c976cb76aaa`. The engine data preparation
option is a separate tools-only commit, `f2f2c87c6c75e4e12f7f44700cea86b44ecec557`.
The sources started from AI `93115941` and engine `7ee717cf`. The arm64
checks used the integrated host at `9f2700f0a8ebaf94dffdf58528d541f67974be7a`.

## Behavior

- `WriteSaveGame` chains once with the full native time. On success it can append
  the existing TPAL record to the chunks stream before compression. Empty records
  add no bytes. A failed append aborts the save. The outer mod metadata stays
  with the host. `EEGameStateLoader::Load` brackets the load, and only
  `EELoadGameStateMemory` reads records after successful whole-game decompression.
  The next handler's long statuses never pass through C int callbacks. The
  palette setup now obtains the record length before passing it to the parser.
- `EEMSelectUnits::PackUnits` gives the shared encoder a fixed-width copy with
  stable ordering by the middle 16 bits. The host owns the remainder, add or
  toggle message type, refusal handling, decoder and locks. With big_selection
  disabled the host packs 63 IDs per message and still sends its own continuations.
  `EEPlayer::ExecuteLocalSelection` disables feedback only for local continuations
  when enabled. The continuation flag stays off the wire. The single-player
  seltest uses a real stack message and the double-click viewport. It refuses
  direct changes during a multiplayer session.
- Native AoC is a simulation mod with a prepared Data folder ahead of the
  base game. When building a fresh mod from both installs, use the engine's
  `tools/data_mod.py make OUT --game AOC --base BASE --aoc-data-order` for
  AoC loose files, AoC archive, base loose files, then base archive. OUT must
  be a disposable staging directory since make replaces its data folders.
  Both orders exclude loose patch databases. The default build remains
  unchanged. The runtime setting explains how to prepare the files when AoC
  is active. It cannot recover files discarded during a previous merge.
  All peers need the same prepared mod. No registry recovery or live path
  mutation runs on native.

## Reproduce offline

Use the [integration environment](a2-integration.md#reproduce) with a built
arm64 host containing the five entries. Run the data order fixture in an
engine checkout containing the tools-only commit.

```sh
export OPENEE64_TARGET=macos-arm64
(cd "$OPENEE64" && "$PY" -IB tools/override_entry.py check && "$PY" -IB tests/mods/map_persistence.py --check-target)
(cd "$OPENEE64" && "$PY" -IB tests/mods/aoc_data_order.py)
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/map_persistence.py --check-target
"$PY" -IB tests/map_list.py --check-target
"$PY" -IB tests/simulation.py --check-target
for check in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$check.py" || exit 1
done
```

All listed checks passed, including the comparison with stock source and
arm64 entry exports. ASan and UBSan fixtures used host memory-file operations,
packing, decoding, local execution and lasso send bodies on synthetic inputs.
They covered exact game-only and record bytes, cursor restoration, truncation,
failed load and append, a timestamp above 32 bits, and positive and negative
errors with zero low words. Stock decoded ID order matched through 1024 IDs.
The 255-byte limit, repeated packing, rejected first message, local feedback
and multiplayer seltest refusal passed. Synthetic SSA and loose-file conflicts
verified both orders, fallbacks and rejection of an already merged input.

## Inventory and next checks

Five matching overrides and next labels. The scoped IR check removes 13
missing targets and seven failed installer calls from these callers. Only
`patch_load_file` gains a legacy installer body. Native record callbacks
replace `patch_save_write` and `patch_memfile_load`. Native selection replaces
`patch_sel_pack`, `patch_lasso_send` and `patch_selection_sound`. Data assembly
replaces `patch_fs_find`. Retired callers no longer need the seven retail
filesystem helpers or six selection helpers. The generated inventory may
still contain unused legacy entries.

The coordinator owns combined strict checks and builds. No game launch,
real saves, data packaging or LAN runs here. Test editor and scenario saves
with palette mesh and panel support integrated. Verify compression and the
outer mod block with a real save, then compare selection and toggle replay
on matched peers with large armies. The fixture uses a synthetic loader and
network queue and cannot establish those results. Existing merged trees
need both source installs to change priority.
