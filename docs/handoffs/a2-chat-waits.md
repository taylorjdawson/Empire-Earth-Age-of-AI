# A2 chat names and timing waits

OpenEE64 #7, local branch `codex/a2-chat-waits` in both forks.

| Revision | Scope |
| --- | --- |
| Engine `976a9e1846b19c93db379f65322ae08efc646930` | Stock comparison |
| Engine `4572fa22efff4d1cd05d2471b8a61ff455c5665b` | Three typed entries and focused host test |
| AI `22c001beedc973a363ead9e5374a8703da6ed2fa` | Caller baseline |
| AI `9ef3cd4abe5d744caf0f4c1065ffe525624f9d22` | Native adapters, policies and tests |
| Combined engine `42d462e468e2f9e94e7acb5381ddfec879ffbc9e` | 659-entry macOS arm64 host used for generation and checks |
| Combined engine `030aa7ba96df7f5e87d71ebeba444d46d9b4a6be` | Final passing rerun, only an unrelated host test changed |

## Ownership

* `EEDrawChatName` is a presentation entry inside `EEUICChatLine::DrawTextA`. The control still runs the base draw, checks showing and time left, owns the clip and both texts, then draws the message once and returns its result. `EEUserInterface::AddChatLogEntry` copies the strings and colour before posting. The main form clears the name on a wrapped continuation.
* The mod copies a matching title and both colours under a short lock. No lock spans rendering or UI posting. It measures the full name, suffix and recipient using the current font, then sends the three pieces through the same clipped draw continuation. The scratch `GEText` uses the referencing constructor and assignment. The implicit copy constructor does not acquire the reference its destructor releases. No copied frame pointer is swapped, mutated or cached. Unknown, evicted and disabled titles take the stock path.
* `RTSWaitForTimerTick` and `NEWaitForSendTick` are simulation entries only at the physics timer and the three-event server send wait. Timer reset, tick accounting, drift, interval changes, shutdown and forced ticks remain in the host. The C callbacks borrow the three event pointers synchronously. Native code forwards through the next entry, translating the wait-any timeout and failure separately from indices 0 through 2. The single-event result passes through unchanged. An unexpected count or timeout wider than the C callback supports goes directly to the host.
* Voice installs speed pacing outside vanilla compatibility and autotest. Autotest installs its own pair. In the native drained path a zero-time poll gives interval, exit and forced events priority before returning an immediate timeout. The server queue size is sampled under `mIncomingPlayerInputsLock`, released before logging or waiting. The prior bounded delay for handed messages is retained.

## Measured change

The branch baseline had seven missing names across eleven calls in chat and three failed installers across five calls in this scope. The focused IR check found zero live missing bodies or failed installers in the tested policies. Both callers of each wait installer remain. The three new overrides each have a matching next label and both engine exports, with no ABI conflict in the three checked units.

* The native name entry and `native_chat_name` replace `patch_chat_line_draw_text`, `eeuic_chat_line_clip_at`, `eeuic_chat_line_get_drawn`, `eeuic_chat_line_get_title`, `eeuic_chat_line_set_title`, `text_set_string`, `text_get_extent_left` and `text_get_extent_right`. These old interfaces remain unsupported for other native callers.
* `patch_sim_wait` and `patch_send_wait` now bind real continuations. Both speed and test send policies call `server_wait_any`. The test send policy also calls the new `server_get_waiting` implementation. Neither send path imports a Windows wait on macOS.
* Generation reported 6,399 names in 26 files, 1,092 by hand and 150 installers left out overall. Those totals include unused interfaces. The coordinator owns combined strict checks and the global inventory.

## Reproduction

Use the project Python as `PY`. In the engine source checkout with the stock revision available, both commands passed.

```sh
"$PY" -IB tools/override_entry.py check
"$PY" -IB tests/mods/chat_waits.py
```

The test compiled just the three changed units, checked a single call per marked entry, verified kinds and lowered signatures and mechanically inlined each default for a whole-unit comparison against stock.

In the AI checkout, set `OPENEE64` to the already built combined engine. These commands passed.

```sh
export OPENEE64_TARGET=macos-arm64
for check in layers style spec_check settings_check gen_openee64; do
    "$PY" -IB "scripts/build/$check.py" || exit 1
done
"$PY" -IB tests/chat_waits.py
```

The fixture compiles the real control draw, text ownership code, native adapters and C policies with AddressSanitizer and UndefinedBehaviorSanitizer. Synthetic graphics, clock, server and event backends exercise hidden and expiring lines, title replacement and eviction, colour snapshots, font balance, positioning, message results, default waits, speed caps, multiplayer pacing, turbo, startup, pending events, failures, in-step and message barriers, delay expiry and uninstall. A first generation attempt against old metadata rejected the new entry. An early caller check caught a retail macro reaching the native header. The typed retail wrapper fixed that leak. The fixture also needed the generated opaque server type.

## Remaining evidence

No full builds, game launches, Windows tests, linked module runs or LAN checks here. The title cache still identifies the last 16 distinct pairs by displayed text, including the original truncation. Identical display names can alias. The fixture does not establish real glyph widths, racing server teardown, timer wake precision or multiplayer determinism. The next offline step is the combined strict gate. Once separately cleared for game testing, compare wrapped chat and font changes, loaded-save startup, turbo toggling, a return from fast speed to normal and shutdown with a pending tick.
