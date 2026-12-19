# Diplomacy screens and kill credit

AI `dd62d9011679b8ad658c6cc0ca37702c84341131` on `codex/a2-diplomacy`
from `bf16aced`, engine `7ee247d53f4ea62ec5ba29399f912d00447056f4`.
Use the [integration environment](a2-integration.md#reproduce).

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/diplomacy.py
"$PY" -IB tests/ui_adapters.py
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

Both sanitizer fixtures and the four repository checks passed. The strict
check exited 1 with 55 IR units, 117/117 matching override references, no
ABI conflicts, one unbound clipping adapter, 558 called missing bodies
(down from 560) and 180 called failed installers (unchanged). No link,
game, save/reload or LAN test.

`diplomacy_rows` and `diplomacy_row_civ` follow the native
`EEUIEDSOpen::ProcessEvent` loop in `EEUIEDiplomacyEvents.cpp`. Controls
19–183 span 15 rows of 11. The fourth control is the civilization label.
The fixture exercises the actual mod open hook after synthetic stock text
for 210 distinct local and opponent slot pairs, including wrong types and
short form checks separately. Verify real labels on form 27 in play.

## Two unresolved hooks

- `patch_exit_confirm` remains a called missing body. In
  `EEUIEMainGameOptionsEvents.cpp`, the exit event passes a file-local
  `OnExitGame(UIForm*)` to `DisplayQuestion`. Neither the event, the
  callback nor the question method has a native override mark. The existing
  `exit_confirm` implements the original response only. Expose the confirmed
  callback in the engine and retain the ordinary path for migration and
  playback checks. Test cancellation and the won-game resign branch.
- `patch_kill_stat` remains a failed installer. Both versions of
  `EEUnit::TakeHit` credit the player specified by `inPlayerNumber` through
  `mSavedGroups.Reset(theSeries, 1)` before invoking `Kill`. The two outer
  methods have marks, but the credit site does not. A death alone cannot
  establish a credit. The base `unit_killed` event reports the last attacker
  later, and AoC's `EEComplexUnit::Kill` omits that event. Expose a typed
  notification at both credit sites with victim, credited player, series
  and amount. Split the mod's accounting from its retail stats write so the
  engine records each credit once. Test self hits, neutral victims, nested
  deaths and series 2 versus 3.
