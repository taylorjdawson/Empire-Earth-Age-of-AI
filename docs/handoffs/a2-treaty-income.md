# A2 · native treaty income on macOS arm64

## Why the event belongs at the source

The retail classifier `stock_add_gathered` recognizes exactly two callers.
An amount, resource, recipient or change in stock cannot identify those
callers on OpenEE64. The same player can receive the same resource and
amount from a deposit, tribute, refund or scenario. Native source now
selects the two credits before normal virtual dispatch.

| Engine source under src/Empire Earth | Decision |
|---|---|
| `User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp`, EEDepositLoad | Credit the **container owner** at the final deposit amount after the variant factor and proximity bonus. Leave gross statistics and carrier clearing alone. This implementation is shared with AoC. |
| `Units/EEUCMiningBuilding.cpp`, Update | Credit the building owner one unit when the mine is depleted by one. Keep the original timer and action guards. |
| `Communications/EEMessage.cpp`, `Player/EEPlayer.cpp`, `Empire Earth/EECheatCodes.cpp` | Tributes, direct resource adjustments, refunds and cheats stay on ordinary AddResource. |
| AoC `EEUCBuilding::Update` | The robotic farm's passive food remains an ordinary credit. The AI treaty contract covers only loads and mining yields. Including this third source would be a separate rules change. |

The engine's non-virtual `EEPlayer::AddGatheredResource(long, long)` has
one simulation mark, `_ZN8EEPlayer19AddGatheredResourceEll`, lowered to
`void (ptr, i64, i64)`. The base delegates once to virtual AddResource.
It leaves the vtable, stock layout, ordinary transfers and computer
resource manager intact. No player state or global provenance flag
is added.

The [AI wrapper](../../openee64/api/player.cpp) uses the selected target's
`$next` spelling. [Economy installation](../../dll/ai/econ.c) registers
[share_taken](../../dll/ai/treaty.c) at that entry for both humans and
computers. Before registration the wrapper forwards the original amount.
The native path never reads a retail return address. Its computer hook
continues to do ordinary accounting on the resulting credit. A recipient
is paid by virtual AddResource directly, so even a reciprocal treaty
cannot pass a share back. The giver's fee comes from GetTributeFee.

Amounts and resource IDs cross the C boundary only in range. Deposits
use UMFloatToLong, bounded to signed 32 bits even on LP64. Mining yields
one. A wider credit outside this contract passes through unchanged.
The share and fee products use 64-bit intermediates to avoid wrapping
before division. Stored remainder and counter widths are unchanged.
This arithmetic also applies to retail. Its original two caller checks
remain in the retail hooks.

## Reproduce in isolated checkouts

Use the two local branches and the same Xcode, Python 3.12, CMake, Ninja
and SHA-checked SDL3, fonts and wgpu inputs as the engine's
`docs/age-of-ai/CHAINS.md`. Keep game data absent. Set `OPENEE64` to
the absolute engine root, `AI` to this repository, `PY` to Python and
`DL` to the local package cache. Set `A2_READER` to a clean checkout at
`70ff4c986d87cafe8e4a491fb31d0f7fca6e89f9`. Set `A2_CONTROL` to the
absolute path to `build/chains-inventory.json` from engine
`f2d4f692618623cd7fe6969ea10104463d30d8cb` with AI
`ca262ebb8298e121622ead26906a79ef2c777b84`. Generate that control on
the **handoff commit** f2d4f69 using its chain_inventory.py after the
A1 baseline in CHAINS.md. The two JSON snapshots stay local.

```sh
export OPENEE64 AI A2_READER A2_CONTROL
export OPENEE64_TARGET=macos-arm64
cd "$OPENEE64"
"$PY" -IB tools/fetch_posix.py --dl "$DL" sdl3 fonts wgpu
"$PY" -IB tools/override_entry.py check
"$PY" -IB tools/xbuild.py game --game ee --target macos-arm64 -j 2 --incremental
"$PY" -IB tests/mods/gather_credit.py --check-target
cd "$AI"
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/treaty_income.py
"$PY" -IB tests/test_openee64.py -v
for test in layers style spec_check settings_check; do
    "$PY" -IB scripts/build/"$test".py || exit 1
done
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

The engine fixture stamps the host and mark digest pair under the ignored
build directory after checking both artifacts, host references and AoC
ownership. The AI test compares that pair, the ordered marks, the full
export set and the existing overrides with the control. To verify refusal,
run generation with OPENEE64 pointing to the prior f2d4f69 arm64 build.
It must fail with zero matches for AddGatheredResource.

## Evidence and limits

Tested engine `7ee247d53f4ea62ec5ba29399f912d00447056f4` on
`codex/a2-gather-credit` and AI `9ca8774808df8367b9d5571d847fd47490de664b`
on `codex/a2-treaty-income`. The clean arm64 build compiled 1,432 host
units and linked 172 AoC units with at most two jobs. The only objects
referencing the new entry were the two producers above. AoC's 410 ordered
overrides were identical to the control. AoC imports no gather entry.

| Check | Chain control | Treaty candidate |
|---|---:|---:|
| Marks / exports | 516 / 39,023 | 517 / 39,026 |
| Matched $next / distinct references | 108/108 | 109/109 |
| IR units on first pass | 55/55 | 55/55 |
| Cross-unit ABI conflicts | 0/1,815 | 0/1,817 |
| Unbound adapters | 7 | 6 |
| Directly called zero bodies / sites / targets from dll/ai | 582 / 1,177 / 25 | 579 / 1,167 / 22 |
| Called failed installers / sites / targets from dll/ai | 187 / 191 / 14 | 186 / 190 / 13 |

The three fewer zero bodies called are the fee and recipient adapters
and the retired retail-only human stock original. Native code no longer
calls the failed human vtable installer. Its existing generated failure
body remains unused. The generator refused the old unmarked host, as
expected. Seven generator and ABI tests and all four repository checks
passed. The engine's existing unit-list ResourceWarning remains.

The ASan/UBSan engine fixture compared the complete producer bodies
against f2d4f69 with controlled game dependencies. Both produced a
15-unit bonus deposit from 8 carried, credited a mine exactly on expiry,
and preserved computer accounting. The first fixture compile failed
on mixed-width min/max. Using the project's platform overloads fixed it.
The prior override fixture, five A1 checks and paratrooper and terrain
repeats on generated AoC sources passed.

The [AI fixture](../../tests/treaty_income.py) compiled the real C treaty
arithmetic, C++ adapters and host credit with synthetic players, relations
and computer bookkeeping. For each of five resources in both directions,
a 28-unit deposit at 25% with a 40% giver fee left 21 with the giver and
paid 5 to the recipient. Twenty-eight single mine credits produced the
same balances. Equal transfers and reciprocal shares generated no further
treaty income. Checks also covered pre-install fallback, opposing stances,
missing or eliminated recipients, remainder resets and integer limits.
A standalone MSVC-target signature probe matched the Microsoft label.
Windows, Linux and retail builds remain untested.

**Strict validation exits 1 before linking.** Six UI adapters are still
unbound. Six table targets still lack overrides. There are 579 directly
called zero bodies, 186 failed installers and both reviewed manual
fallbacks. Static counts do not measure runtime reachability. Next inspect
`tile_is_space` on dock placement and map generation and the unresolved
transport installers. Keep the strict check active. Retail data checks
and conversion skipped absent inputs. No game, module deployment,
live income accounting, save/reload or multiplayer validation took place.
