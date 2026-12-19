# Computer player lifetime, menus and mesh checks

The player changes pair [host 7812ffe](https://github.com/taylorjdawson/OpenEE64/commit/7812ffe5c1005eb5c7a57dfb145d19ac3a05aff7)
with AI `d440374a`. The menu changes pair [host 8cd5a77](https://github.com/taylorjdawson/OpenEE64/commit/8cd5a77e96a22854704409485a88fe67e29ac9fe)
with AI `be36ba97`. Use the [integrated build](a2-integration.md) for
the complete host and renderer fixes.

## Reproduce

From the AI root use the environment in the integration guide. Keep both
histories for the comparisons and generate the API before the AI tests.

```sh
"$PY" -IB "$OPENEE64/tests/mods/player_events.py" --check-target
"$PY" -IB "$OPENEE64/tests/mods/epoch_span.py"
"$PY" -IB tests/player_events.py
"$PY" -IB tests/menu_guards.py
"$PY" -IB tests/wall_buffers.py
```

- Both editions ask about a color only for a computer slot at creation.
  Ordinary palette reads and observer slots cannot advance the persona
  sequence. The host copies the result. Teardown notifies the mod before
  the first manager goes away. The callback clears all matching slots.
  The host still owns the destructor. Check a long session, return to menu,
  reload and repeated editor transitions before claiming live behavior.
- The native summary bounds its local interval to the loaded epoch chain.
  A reversed range would wrap during unsigned subtraction. The fixture
  compares all valid intervals for 1, 14, 15 and 27 epochs to the prior
  host and exercises empty and oversized ranges. The retail x86 thunk
  still serves the original build. No reported crash was reproduced.
- The menu test compares all 16 button availability combinations with the
  original C rule and checks custom positions and repeats. The editor map
  constructor posts the action. The command checks the host size count
  and rejects unknown types. Check real map generation and AoC layouts.
- Wall meshes require readable standard CPU vertex and triangle storage.
  Validate every frame, level of detail and material span before editing.
  Unsupported arrays, truncated indices and invalid spans stop the optional
  change. The fixture covers both valid and rejected inputs under sanitizers.
  Check actual wall appearance, wreck geometry and ownership during reload.

No private data, configuration, saves or game launch are needed for these
checks. They do not establish visual, timing or multiplayer parity.
