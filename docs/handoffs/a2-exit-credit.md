# Confirmed exit and credited kills

AI base `c9274230d8f0083cbbb8c4a1909433f1c8145c91`, engine
`87f80923acd76a3d5c7315d66df25d917d69dc26` on `codex/a2-exit-credit`.
These two simulation marks address the open items in [the diplomacy
handoff](a2-diplomacy.md#two-unresolved-hooks).

- `patch_exit_confirm` uses `EEExitAfterConfirmation()`. The game still owns
  the question and the migration and playback checks. A qualifying win
  sends one resignation instead of leaving. Ordinary exits continue
  through the next handler to the host's `EEExitGame()`. The direct
  diplomacy command can still reach the ordinary response without the
  menu, so that response retains its own session checks.
- `patch_kill_stat` uses `EEPlayer::CreditKill(EEUnit*, long)` in both
  versions of `EEUnit::TakeHit`. The credited player comes from the hit's
  player number. The observer gets the victim on the stack, the series
  (2 for buildings, 3 for units) and a credit of one. The next handler
  writes the stock stat once before `Kill`. The retail thunk still writes
  its own stat. No dependency on the later death event.
- The treaty fixture now extracts only the resource method body because
  the new player method follows it.

## Offline checks

Set `PY` and `OPENEE64` as in [the integration setup](a2-integration.md#reproduce).
Run from the AI checkout.

```sh
export OPENEE64_TARGET=macos-arm64
(cd "$OPENEE64" && "$PY" -IB tests/mods/exit_credit.py && "$PY" -IB tools/override_entry.py check)
"$PY" -IB tests/exit_credit.py
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

Passed source parity against engine `7ee247d5`, build-list coverage, all
four AI checks and the C/C++ address and undefined behavior sanitizer
fixture. The fixture exercises the actual menu, adapters, diplomacy
callbacks and host credit branch with synthetic players, session state,
AI dependencies and next labels. It checks cancellation, migration,
playback, ordinary and won exits, self and neutral exclusions, nested
credit attribution and observer, write and death order. The treaty
sanitizer fixture also passed with temporary type and next declarations.

## Paired validation still required

After the combined host and AoC build and AI binding generation, run

```sh
(cd "$OPENEE64" && "$PY" -IB tests/mods/exit_credit.py --check-target)
"$PY" -IB tests/exit_credit.py --generated
"$PY" -IB tests/treaty_income.py
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

The expected inventory change is one fewer called missing body
(`patch_exit_confirm`) and one fewer called failed installer
(`patch_kill_stat`). Combined inventory, linking, live UI, multiplayer
resignation delivery, saved stats and LAN parity remain unverified.
