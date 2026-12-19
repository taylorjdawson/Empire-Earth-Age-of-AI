# Native scenario commands and test harness

This branch starts at AI `22c001be` and engine `976a9e18`. Use engine `fb535993`
**and** correction `0d07ccd` together, then AI `d29b0fec` and `0a355764`.
The latter includes the retail alias placement from integration `58485450`.
Keep the `sm_` aliases after the block read by the generator.

## Dispatch and behavior

* The marked simulation method is `EEPhysics::RunSimulationTick`. The two
  EE paths in the normal scheduler and the owed-tick loop call it. Its body
  calls virtual `Tick()` once. Marking `Tick` itself selected an AoC body
  missing the player and tick-end announcements. Keep it unmarked.
* The other new engine entries are `EEMStartLoading::Execute`,
  `EECPUnitManager::BalanceProduction`, `EESeedGameRandom` and
  `EESaveDonePop`. The seed entry wraps four game seeding sites. The save
  entry wraps only the successful close. A queued pipe save delegates to
  the stock action with a thread-local scope around execution. Ordinary
  saves still close their form. The two reused entries are
  `EEPlayIntroMovies` and `EECPResourceManager::SendToGather`.
* Native `trig` commands borrow typed manager and wrapper lists and check
  indices at access. They use native strings, timed-effect element size,
  condition and object evaluation, effect execution and edition-specific
  class ranges. The 500 ms interval mirrors the engine-local constant.
* Spawn and stop use constructed messages. Camera centering and saving use
  queued, refcounted actions. Combo selection checks the control type and
  line before firing. Damage uses virtual dispatch and wall planning owns
  its output vector. The AI switch command refuses non-computer players and
  leaves activation to the scenario effect. Current diplomacy callers all
  pass zero for the map option.
* Gather observes the worker and resource while forwarding the original
  storage pointer. Production has a void return. Both use
  `native_trace_orders` because the retail callback signatures narrow a
  pointer or expect a result. The unused retail installers remain listed
  as unsupported. Other trace selectors may already have owners. Inspect
  the installed count before relying on a trace. Native diagnostics use
  vector sizes, goal kinds, drop unit serials and path-area identifiers
  in place of retail addresses and memory dumps.

## Reproduce offline

Use the paired build environment from [the integration handoff](a2-integration.md).
Set `PY` to the environment Python and `OPENEE64` to the linked arm64 host
with these engine entries. Run from the AI checkout.

```sh
export OPENEE64_TARGET=macos-arm64
(
    cd "$OPENEE64" || exit 1
    "$PY" -IB tools/override_entry.py check &&
    "$PY" -IB tests/mods/scenario_tests.py
) || exit 1
"$PY" -IB scripts/build/gen_openee64.py || exit 1
for t in scenario_tests scenario_harness simulation editor_placement editor_controls
do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

The engine checks passed on `0d07ccd`. Eight compiled units verified five
mark signatures and kinds, the stock bodies against `976a9e18` after
normalizing the wrapper calls, and absence of a mark on `Tick`. The AI
checks passed against the shared linked host. The ASan and UBSan fixtures
ran the C command parser with 122 generated accessors and instrumented
engine objects. Cases include malformed and out-of-range effects, null
wrappers, mismatched manager lookups, both class ranges, queue ownership,
a throwing save, failed and successful saves, duplicate tick registration,
original dispatch and native vector counts. The harness also compiles the
C caller and seven handwritten C++ units to IR and checks the seven host
entries and their original targets.

Comparing direct C calls in unoptimized arm64 IR with the pre-batch
inventory gave 180 to 47 called missing names and 47 to 40 called
unsupported installers, with no new names. This includes all 102 missing
names from `test/scen.c` and 31 more. The seven installers removed from
the called set were `patch_phys_step`, `patch_start_exec`, `patch_srand`,
`patch_skip_intro`, `patch_save_done_pop`, `patch_train_citizens` and
`patch_gather`. These are branch-local counts before other batches.

## Remaining evidence

The coordinator owns pause, the two wait hooks, random map, network game,
takeover, the combined strict inventory and the full link. No live games
or game assets were used. Validate both editions with real scenarios,
especially queued effects, activation, event delivery, identical seeds and
step counts, load and save success or failure, ordinary menu saves after
pipe saves, UI transitions and orders. The fixtures do not establish
cross-thread scheduling, reentrant menu saves inside a pipe save, or
multiplayer parity. Recheck performance with the harness off and on.
