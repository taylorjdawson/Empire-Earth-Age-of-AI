# Empire Earth: Age of AI on Apple Silicon

This is the AI fork. Use [OpenEE64's project handoff](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/STATUS.md)
for current work, the [paired checkout guide](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/PAIRING.md)
for reproduction and [pair.json](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/pair.json)
for exact source revisions. These links intentionally follow the engine's
coordination branch. Historical commits may predate these instructions.

1. Read [CONTRIBUTING.md](CONTRIBUTING.md). Check the current branch, HEAD,
   remotes and working tree in each checkout. Fork `main` carries the guide.
   Start Mac work from the AI commit in the manifest on a new `codex/`
   branch. Use separate clean checkouts or worktrees. Check [engine issues](https://github.com/taylorjdawson/OpenEE64/issues)
   and claim a specific task and branch when authorized. Coordinate the
   native port on [OpenEE64 #7](https://github.com/taylorjdawson/OpenEE64/issues/7).
2. Keep strategies, settings, native adapters and generator tests here.
   Engine entry points, AoC, classic builds, diagnostics and multiplayer
   validation belong in [the engine fork](https://github.com/taylorjdawson/OpenEE64).
   Use `OPENEE64` to select the engine checkout. Regenerate bindings from
   source for `macos-arm64`. Keep the strict pre-link check enabled.
3. Use offline fixtures first. Reserve game use on [OpenEE64 #5](https://github.com/taylorjdawson/OpenEE64/issues/5)
   and run one game per Mac with isolated, disposable profiles. Protect
   existing installations. Keep game assets, personal paths, credentials,
   saves, raw traces, logs, generated bindings and binaries out of commits.
4. Record exact commits, commands, observed results, failures, skips and
   next work. Update the engine handoff with the tested pair when publishing
   a checkpoint. A passing fixture alone cannot establish playable AI or LAN.
5. Push only to the two taylorjdawson forks. Keep portable fixes and their
   tests independent of fork defaults and coordination docs. For a possible
   contribution, replay just those commits on the relevant upstream base
   and retest there. Obtain explicit approval before opening any upstream PR.
