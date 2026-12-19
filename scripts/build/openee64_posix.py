"""The mod's native module for OpenEE64 on Linux or macOS (scripts/build/openee64.sh, OPENEE64_TARGET): OpenEE64's
own POSIX module step (its tools/xbuild.py posix_module, the one that builds Art of Conquest's module in
`xbuild.py game`) over openee64/, against the game built for that target in <OpenEE64>/build/xbuild/<target>/game
(its exported names and marked functions: build the game there first, `python -I tools/xbuild.py game --game ee
--target ...`).
The complete module and its runtime files go to that folder's mods/Age of AI/.
linux-x86_64 builds on Windows (OpenEE64's sysroot: tools/fetch_posix.py); macOS needs a Mac (the SDK).
usage: python -I -B scripts/build/openee64_posix.py <OpenEE64's tree> <target> [jobs] [--check]
--check runs only the macOS IR check, without building or deploying a module."""
import argparse
import pathlib
import sys
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('engine', type=pathlib.Path)
parser.add_argument('target')
parser.add_argument('jobs', type=int, nargs='?', default=8)
parser.add_argument('--check', action='store_true')
args = parser.parse_args()
O = args.engine.resolve()
TARGET = args.target
JOBS = args.jobs
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
REPO = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(O / "tools"))
import ee  # noqa: E402  (OpenEE64's)
import native_mod  # noqa: E402
import xbuild  # noqa: E402

ee.set_game("ee")   # the mod is Empire Earth's (Art of Conquest beside it is a mod too)
t = xbuild.Target(TARGET)
if not t.posix:
    sys.exit("openee64_posix.py: %s is not Linux or macOS (Windows: openee64.sh without OPENEE64_TARGET)" % TARGET)
out = t.out / "game"
if not (out / "overridable.json").exists():
    sys.exit("openee64_posix.py: no game built in %s: python -I tools/xbuild.py game --game ee --target %s"
             % (out, TARGET))
# the game's headers as xbuild gives a module (its renderer's and SDL's not: the layer includes none of them)
third = O / "src" / "ThirdParty"
inc = [xbuild.COMPAT, O / "include", third / "dmusic" / "include", third / "lua" / "src", third / "stb",
       *[O / "src" / d for d in ee.EEX_INCLUDE_DIRS]]
folder = REPO / "openee64"
plat = xbuild.posix_module(t, out, folder, inc, ["-O1"])
if t.os == "macos":
    import openee64_check
    texts = openee64_check.compile_ir(plat, folder, JOBS)
    if not openee64_check.check(texts, plat, folder):
        sys.exit("Unresolved macOS bindings. No module built.")
    del texts
if args.check:
    if t.os != "macos":
        sys.exit("--check requires a macOS target")
    sys.exit(0)
import openee64_layout
# Keep native_mod's raw copy outside the discoverable mods tree. Its build
# diagnostics still go to out/native/openee64. Only publish a complete package.
(out / "native").mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(dir=out / "native") as scratch:
    raw = pathlib.Path(scratch).resolve() / "raw"
    module = native_mod.build(plat, out, folder, raw, JOBS, keep=False)
    module = openee64_layout.package(module, out / "mods")
print("openee64_posix: %s" % module)
