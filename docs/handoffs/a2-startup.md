# Native startup diagnostics

For [#7](https://github.com/taylorjdawson/OpenEE64/issues/7), start with
engine `7ee717cf` and AI `93115941`. Engine `537a658` marks the second
parser pass and command-line save request. The first pass runs before mod
startup and remains untouched. Each native entry calls the next handler
exactly once, including when diagnostic logging is off.

The observer records start and return status without receiving arguments
or a save name. Success means the engine queued a load. It does not
establish that the save was restored. When autotest and local logging are
enabled, a simulation time sample appears on the first test tick, every
10,000 simulation milliseconds or later, and when time moves backward.
It is a progress record, not a wall-clock hang detector. The Windows
test service still expects its retail clock address and cannot watch a
Mac session through this record. No additional network service is used.

Use the [paired environment](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/PAIRING.md)
with a built arm64 host and run from the AI root.

```sh
"$PY" -IB "$OPENEE64/tests/mods/startup.py" --check-target
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/startup.py
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" macos-arm64 3 --check
```

The engine check compares the command-line source against the original
revision and verifies both call sites. The sanitizer fixture covers
nested dispatch, null arguments, full-width return values, logging off,
clock reset and wraparound. The isolated check on engine `b645b82`
matched 141 overrides and found 370 called placeholders and 153 failed
installers. It stopped before link. The combined counts belong in
[the integration handoff](a2-integration.md). No game or live log ran.
