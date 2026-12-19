"""Package the linked Age of AI module, or stage the package for an isolated POSIX trial.

The command line takes the built "Age of AI" folder, a private writable data
copy and a fresh output directory. For --aoc put the paired expansion in the
data copy's Mods/Art of Conquest first. No game or module is executed.
"""
import argparse
import configparser
import os
from pathlib import Path
import shutil
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gen_openee64_settings as settings

ROOT = Path(__file__).resolve().parents[2]
AI = 'Age of AI'
AOC = 'Art of Conquest'
SYNC = ('ageofai/personalities/*.eeai', 'ageofai/personalities/mod/*.eeai')
# Ship the repository's scripts, never arbitrary local files in the source or raw module tree.
PERSONALITIES = ('_template', 'baumeister', 'eroberer', 'fuchs', 'haendler', 'hitzkopf', 'ritter',
                 'mod/computer', 'mod/prompt', 'mod/system', 'mod/units')


def assets():
    """Relative paths within the package mapped to source-controlled inputs."""
    files = {'mod.ini': 'openee64/mod.ini', 'Strings/0409.txt': 'openee64/Strings/0409.txt',
             'ageofai/LICENSE.txt': 'LICENSE', 'ageofai/LICENSE-EXCEPTION.txt': 'LICENSE-EXCEPTION'}
    for name in ['language.eeai', 'setup.eeai', 'texfix.eeai', 'README.txt', 'personalities/README.md',
                 *['personalities/' + p + '.eeai' for p in PERSONALITIES]]:
        files['ageofai/' + name] = 'config/' + name
    return files


def regular(path):
    if path.is_symlink() or not path.is_file() or not path.stat().st_size:
        raise ValueError(f'expected a nonempty regular file at {path}')
    return path


def check_module(folder, name, suffix):
    mod = configparser.ConfigParser(interpolation=None)
    mod.read_string(regular(folder / 'mod.ini').read_text(encoding='latin1'))
    section = mod['Mod']
    native, identity = ('ageofai', 'grille.ageofai') if name == AI else ('aoc', 'unearthed.aoc')
    if (section.get('Id'), section.get('Name'), section.get('Native'), section.get('Kind')) != (
            identity, name, native, 'simulation'):
        raise ValueError(f'unexpected {name} module identity in {folder}')
    if name == AI:
        sync = tuple(p.strip() for p in section.get('Sync', '').split(','))
        if sync != SYNC or section.get('DefaultOn', '0') != '0':
            raise ValueError('expected opt-in Age of AI with both personality Sync patterns')
    # EEModReadProgram requires one marker. Also pin xbuild.GAME_NAMES for this EE pair.
    module = regular(folder / (native + suffix))
    raw = module.read_bytes()
    mark = b'EE-MOD-PROGRAM '
    if raw.count(mark) != 1 or raw.split(mark, 1)[1].split(b'\0', 1)[0].lower() != b'empire-earth':
        raise ValueError(f'{module} must carry exactly one empire-earth program marker')
    return module


def contents(suffix):
    if suffix not in ('.dylib', '.so'):
        raise ValueError('expected a POSIX native module')
    return {*assets(), 'ageofai' + suffix, 'config.ini', 'ageofai/ageofai.ini'}


def check_tree(folder, suffix):
    # Reject extra files, including logs or test settings left by a running copy.
    paths = contents(suffix)
    allowed = paths | {parent.as_posix() for p in paths for parent in Path(p).parents}
    if folder.is_symlink() or not folder.is_dir():
        raise ValueError(f'expected a package directory at {folder}')
    for entry in folder.rglob('*'):
        if entry.is_symlink() or entry.relative_to(folder).as_posix() not in allowed:
            raise ValueError(f'unexpected package entry {entry}')
    for path in paths:
        regular(folder / path)
    # Limits in ee/EEModSync.h. An oversized file is silently absent from the mounted set.
    synced = [p for pattern in SYNC for p in folder.glob(pattern)]
    sizes = [p.stat().st_size for p in synced]
    if len(sizes) != len(PERSONALITIES) or max(sizes) > (1 << 20) or sum(sizes) > (2 << 20):
        raise ValueError('personality scripts do not fit the synced file set')
    return check_module(folder, AI, suffix)


def package(module, mods, source=ROOT):
    """Publish only after the complete runtime layout passes validation."""
    suffix = module.suffix
    contents(suffix)
    if module.name != 'ageofai' + suffix:
        raise ValueError('expected the ageofai native module')
    if mods.is_symlink():
        raise ValueError('expected a local build output directory')
    if (mods / 'openee64/mod.ini').exists():
        raise ValueError('prior raw mods/openee64 folder in this build, move it outside mods before rebuilding')
    mods.mkdir(parents=True, exist_ok=True)
    target = mods / AI
    if target.exists() or target.is_symlink():
        check_tree(target, suffix)
    sections = settings.settings_read.read_all()
    with tempfile.TemporaryDirectory(dir=mods.parent) as tmp:
        fresh = Path(tmp) / AI
        for dst, src in assets().items():
            path = fresh / dst
            path.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(regular(source / src), path)
        shutil.copy2(regular(module), fresh / module.name)
        for name, generate in [('config.ini', settings.config_ini), ('ageofai/ageofai.ini', settings.mod_ini)]:
            with (fresh / name).open('x', encoding='utf-8', newline='\r\n') as stream:
                stream.write(generate(sections))
        check_tree(fresh, suffix)
        previous = Path(tmp) / 'previous'
        if target.exists():
            target.rename(previous)
        try:
            fresh.rename(target)
        except OSError:
            if previous.exists():
                previous.rename(target)
            raise
    return target / module.name


def stage(folder, data, out, aoc=False, pt_rate=None):
    """Prepare one fresh trial without editing either built mod or an existing profile."""
    suffix = '.dylib' if (folder / 'ageofai.dylib').is_file() else '.so'
    check_tree(folder, suffix)
    mods = data / 'Mods'
    if data.is_symlink() or not data.is_dir() or mods.is_symlink():
        raise ValueError('expected a private data copy with a local Mods directory')
    if any(p.name.casefold() == 'mods' and p.name != 'Mods' for p in data.iterdir()):
        raise ValueError('ambiguous Mods directory casing in data copy')
    if out.resolve() == data.resolve() or out.resolve().is_relative_to(mods.resolve()):
        raise ValueError('keep the profile separate from the mod folders')
    if out.is_symlink() or (out.exists() and (not out.is_dir() or any(out.iterdir()))):
        raise ValueError('use a fresh output directory')
    if pt_rate is not None and pt_rate <= 0:
        raise ValueError('expected a positive PT rate')
    order = [AI]
    if aoc:
        expansion = mods / AOC
        if expansion.is_symlink():
            raise ValueError('use a private copy of Art of Conquest')
        check_module(expansion, AOC, suffix)
        for file in ('config.ini', 'data.lua', 'Strings/0409.txt'):
            regular(expansion / file)
        # data_mod.make_files preserves the source installation's Db casing.
        db = [p for p in (expansion / 'Data').iterdir() if p.name.lower() == 'db']
        if len(db) != 1 or db[0].is_symlink():
            raise ValueError('expected a single expansion database directory')
        regular(db[0] / 'dbcivpowers.dat')
        order.insert(0, AOC)
    if mods.exists() and {p.name for p in mods.iterdir()} != ({AOC} if aoc else set()):
        raise ValueError('expected fresh Mods containing only the requested expansion')
    target = mods / AI
    for path in contents(suffix):
        if len(os.fsencode(target.resolve() / path)) >= 260:
            raise ValueError('use a shorter data root for MAX_PATH (260 bytes)')
    config = '[Mods]\n' + ''.join(f'{name} = 1\n' for name in order)
    if pt_rate is not None:
        config += f'[Game]\nMin PTs per Second = {pt_rate}\nMax PTs per Second = {pt_rate}\n'
    out.mkdir(parents=True, exist_ok=True)
    mods.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=mods) as tmp:
        copy = shutil.copytree(folder, Path(tmp) / AI)
        check_tree(copy, suffix)
        with (out / 'config.ini').open('x', encoding='ascii') as stream:
            stream.write(config)
        try:
            copy.rename(target)
        except OSError:
            (out / 'config.ini').unlink()
            raise
    return target


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package', type=Path)
    parser.add_argument('--data', type=Path, required=True, help='fresh private data copy')
    parser.add_argument('--out', type=Path, required=True, help='new or empty harness output directory')
    parser.add_argument('--aoc', action='store_true', help='require and enable the paired expansion first')
    parser.add_argument('--pt-rate', type=int, help='pin both PT rates here, not in posix_game.py')
    args = parser.parse_args()
    try:
        target = stage(args.package, args.data, args.out, args.aoc, args.pt_rate)
    except (ValueError, KeyError, configparser.Error, OSError) as exc:
        parser.error(str(exc))
    print(f'Staged {target} with load order in {args.out / "config.ini"}')


if __name__ == '__main__':
    main()
