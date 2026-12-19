"""Check the signed, private macOS trial bundle without starting a game."""
import argparse
from pathlib import Path
import re
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts/test'))
from openee64_trial import table


def output(*args):
    return subprocess.check_output(args, text=True)


def exports(binary):
    if output('lipo', '-archs', binary).strip() != 'arm64':
        raise ValueError('expected arm64')
    subprocess.run(['codesign', '--verify', '--strict', binary], check=True)
    return set(output('nm', '-gUj', binary).splitlines())


def check_module(host, module, entries, expected):
    public = exports(module)
    if not {'_EEModMain', '_EEModProgram', '_EEModOverrides'} <= public:
        raise ValueError('missing module entry')
    names = {'_' + n for n in entries}
    chains = {n.removesuffix('$next') for n in public if n.endswith('$next')}
    if len(names) != expected or names != chains or not names <= public & host:
        raise ValueError('incomplete override chain')
    imports = set()
    for line in output('nm', '-um', module).splitlines():
        symbol, owner = re.search(r'(\S+) \(from (executable|libSystem|libc\+\+)\)$', line).groups()
        if owner == 'executable':
            imports.add(symbol)
    if not imports or imports - host:
        raise ValueError('unresolved host import')
    return len(imports)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--game', required=True, type=Path)
    parser.add_argument('--app', required=True, type=Path)
    args = parser.parse_args()
    subprocess.run(['codesign', '--verify', '--strict', args.app], check=True)
    contents = args.app / 'Contents'
    host = exports(contents / 'MacOS/empire-earth')
    if host != exports(args.game / 'empire-earth'):
        raise ValueError('bundle exports differ from the build')
    mods = contents / 'Resources/Mods'
    aoc, ai = [table(args.game, name) for name in ('Mod', 'openee64')]
    for binary, names, count in [('Art of Conquest/aoc.dylib', aoc, 410), ('Age of AI/ageofai.dylib', ai, 286)]:
        imports = check_module(host, mods / binary, names, count)
        print(f'{binary} verified {imports} host imports and {count} override chains')
    print(f'{len(host)} host exports, {len(aoc & ai)} shared overrides')


if __name__ == '__main__':
    main()
