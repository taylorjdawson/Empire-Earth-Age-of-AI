# A2 aircraft crash and splash effects

Engine `57d8967f` plus `233f572`, AI `f632aa9f` plus `25015d4b`.
The arm64 AI checks used the integration host built at `cfbfd75`.
The focused pair also passed on `8d58aaa` after the engine inventory test changed.

## Four bindings

| Installer in collect_install | Simulation entry |
|---|---|
| patch_air_crash_effect | EEAirplaneCrashEffect |
| patch_heli_crash_effect | EEHelicopterCrashEffect |
| patch_air_crash_splash | EEAirplaneCrashSplash |
| patch_heli_crash_splash | EEHelicopterCrashSplash |

The two airplane Step2 implementations and the shared helicopter Step2
retain the original movement, water and impact tests. AoC still excludes
landing and space where required and places its impact decal independently.
Each helper wraps one effect manager call. Creating an effect advances the
manager's saved handle counter, so these entries are simulation hooks.

The native C hooks decide whether to suppress creation. A false decision
or absent hook goes to the site's own next handler exactly once. It receives
the original manager, unit or point reference and effect. The native long
result survives the chain. The decision borrows the pointers and receives
a copy of the splash coordinates. No handle, keep-unit request, tag or goal
is supplied at these sites. Only the manager owns the new effect's list
reference. Retail still calls its original functions.

The existing six-install sequence and its `g_uc_installed` guard remain in
place. The native live walk alone does not authorize the copied producer.
With it disabled, stock impact effects remain active. The suppression
branch requires ownership, fill mode 2, remains sinking and remains physics.
The effects step and unit removal have separate lifetime hooks.

## Reproduction and evidence

Set `PY` to Python 3.12 and `OPENEE64` to a paired engine checkout with the
arm64 host built. Keep the pre-hook revision available for source comparison.
From the AI checkout run

```sh
export OPENEE64_TARGET=macos-arm64
(cd "$OPENEE64" && "$PY" -IB tests/mods/aircraft_effects.py && "$PY" -IB tools/override_entry.py check)
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/aircraft_effects.py --check-target
"$PY" -IB tests/render_fill.py
"$PY" -IB tests/render_walk.py
for check in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$check.py" || exit 1
done
```

* Both editions compiled the expected four direct calls with three
  pointer arguments and a 64-bit result. Substituting the forwarding
  bodies reproduced the pre-hook Step2 text exactly, including AoC.
  The mark check passed.
* The sanitizer fixture exercised the C installers and both branches of
  the C callbacks, comparing 32 settings combinations per site. It checked
  independent installation, replacement, removal, detail filtering, unknown
  effect kinds and a setup failure with zero low 32 bits. The host creation,
  insertion and cleanup bodies released all 142 synthetic effects. The
  reference counter, handle increments, list and map were checked.
* The compiled C caller and C++ adapter resolved all four distinct next
  labels. None of the four installers remains in generated left_out.cpp.
  Render fill, render walk and all four repository checks passed.

Generation initially rejected the old host without the new entries.
It passed after the integration rebuild. A source-only checkout lacks
the arm64 override manifest needed by the AI tests. On the combined
host, `"$PY" -IB tests/render_passes.py` reached the unrelated media
fixture and failed to compile because this AI baseline lacks the new
`AcquireMediaModel` and `EEMediaModel` test definitions. Repeat it with
the matching media changes during integration.

No full build, game, visual comparison, save or LAN trial was run here.
Integration still needs to check the paired modules and the complete
installer chain. Before enabling the copied producer, verify single
splash and impact creation, wreck lifetime and decal placement in play.
