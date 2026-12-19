# Scenario editor input and palette scans

[Issue #7](https://github.com/taylorjdawson/OpenEE64/issues/7) · [Integrated controls](a2-integration.md)

Starting from AI `8b9f2ddf` and host `a1508130`, the arm64 scan went
from 544 to 537 called placeholders in isolation. All 127 override
references matched. The strict check still exited 1 with 170 unavailable
installers and the UI clipping adapter pending on that base.

- The editor owns its selection. The pick at the mouse position yields
  one reference. Read the ID before releasing it, including world unit
  zero. A miss returns UINT32_MAX. Copy all three coordinates of the
  right-click position from the native control.
- Halt clears the queue and the current goals before starting idle and
  notifying the unit class. Use the same path as post-cast recovery.
- The palette scans the bottom row too. Its index is relative to the
  start of each row. Use typed row and point strides on Apple silicon.

With the paired environment from the engine checkout, run from the AI root.

```sh
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/editor_input.py
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" macos-arm64 2 --check
```

The sanitizer fixture uses the real adapters with synthetic objects.
It and the layers, style, spec and settings checks passed. Live editor
orders, undo, painting and reference lifetimes still need verification.
Other editor handlers and installers remain in the strict inventory.
