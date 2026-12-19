# Post-game statistics on Apple silicon

[Issue #7](https://github.com/taylorjdawson/OpenEE64/issues/7) · [Combined checks](a2-integration.md)

From AI `7242c578` and engine `e8ed25ed`, engine change `1180b0b`
wraps three operations at the post-game screen. With no override the
engine uses its original UGraph methods. Summary totals that contain
only a single point keep their direct calls.

On Mac, enabling the graph changes in `stat_graphs_install` uses the
host's point and vector types throughout. Increasing timestamps append
and update the extrema. A duplicate or out-of-order append goes to the
original method. Pruning keeps the largest value per timestamp. Combining
two ordered lines takes the last sample at or before the requested time,
matching the paired engine's corrected `UGGetValueAt`. The retail lookup
uses the following point instead. Empty lines, different time grids and
unequal series counts are supported. An unordered input or aliased output
delegates before changing the destination.

Use the [paired environment](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/PAIRING.md)
with the arm64 host already built. Run from the AI root.

```sh
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/summary_graphs.py
"$PY" -IB tests/test_openee64.py -v
```

The sanitizer fixture compares the candidate with the actual UGraph
methods and USort using synthetic colors, strings and points. It also
exercises 50,000 ordered samples. With engine `3117c0b`, the isolated
graph branch compiled 56 units to IR, matched 130 overrides and removed
18 called placeholders and three failed installers. The strict check
still exited 1 with 442 and 165 respectively. The epoch-row guard needs
its own typed entry. No real statistics screen or exit timing was tested.
