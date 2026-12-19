"""Offline POSIX packaging and data-root tests. No native module is loaded."""
import configparser
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

root = Path(__file__).resolve().parents[1]
host = Path(os.environ['OPENEE64']).resolve()
sys.path[:0] = [str(root / 'scripts/build'), str(host / 'tools')]
import native_mod
import openee64_layout as layout
import xbuild

ai = 'Age of AI'
aoc = 'Art of Conquest'
image = b'fixture\0EE-MOD-PROGRAM empire-earth\0end'


def write(file, data):
    file.parent.mkdir(parents=True, exist_ok=True)
    file.write_bytes(data)


def files(root):
    return {f.relative_to(root).as_posix(): f.read_bytes() for f in root.rglob('*') if f.is_file()}


class Layout(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix='AI trial ')
        self.addCleanup(tmp.cleanup)
        self.work = Path(tmp.name)
        self.mods = self.work / 'game/mods'
        self.raw = self.work / 'raw/ageofai.dylib'
        self.data = self.work / 'private data'
        self.data.mkdir()
        self.out = self.work / 'test output'
        write(self.raw, image)
        write(self.raw.parent / 'config.ini', b'stale')
        write(self.raw.parent / 'private.log', b'private')
        self.package = layout.package(self.raw, self.mods).parent
        self.assertEqual(self.package, self.mods / ai)

    def expansion(self):
        exp = self.data / 'Mods' / aoc
        for name in ('mod.ini', 'config.ini'):
            write(exp / name, (host / 'src' / aoc / 'Mod' / name).read_bytes())
        write(exp / 'aoc.dylib', image)
        for name in ('data.lua', 'Data/DB/dbcivpowers.dat', 'Strings/0409.txt'):
            write(exp / name, b'fixture')
        return exp

    def test_package(self):
        tree = files(self.package)
        self.assertEqual([ai], [p.name for p in self.mods.iterdir()])
        desc = self.package / 'mod.ini'
        self.assertEqual(native_mod.mod_ini_value(desc, 'Id'), 'grille.ageofai')
        self.assertEqual(native_mod.mod_ini_value(desc, 'Native') + xbuild.NATIVE_SUFFIX['macos'], 'ageofai.dylib')
        self.assertEqual(xbuild.GAME_NAMES['ee'][0], 'empire-earth')
        self.assertEqual(tree['ageofai.dylib'], image)
        self.assertEqual(tree['Strings/0409.txt'], (root / 'openee64/Strings/0409.txt').read_bytes())
        self.assertNotIn('private.log', tree)
        self.assertNotIn('module.build', tree)
        self.assertEqual(len(tree), 23)
        for name in ('language.eeai', 'setup.eeai', 'texfix.eeai', 'README.txt'):
            self.assertEqual(tree['ageofai/' + name], (root / 'config' / name).read_bytes())
        for name in ('LICENSE', 'LICENSE-EXCEPTION'):
            self.assertEqual(tree['ageofai/' + name + '.txt'], (root / name).read_bytes())
        players = root / 'config/personalities'
        self.assertEqual(files(self.package / 'ageofai/personalities'),
                         {p: b for p, b in files(players).items() if p.endswith('.eeai') or p == 'README.md'})
        patterns = native_mod.mod_ini_value(desc, 'Sync').split(',')
        synced = [p for pattern in patterns for p in self.package.glob(pattern.strip())]
        self.assertEqual(len(synced), 11)
        self.assertEqual({p.name for p in synced if p.parent.name == 'mod'},
                         {'computer.eeai', 'system.eeai', 'prompt.eeai', 'units.eeai'})
        ini = configparser.ConfigParser(interpolation=None)
        ini.read_string(tree['config.ini'].decode())
        keys = [k for k in ini if k != 'DEFAULT' and ini[k]['Type'] != 'header']
        self.assertTrue(keys and all(ini[k]['Startup'] == '1' for k in keys))
        self.assertIn('turn_fix', keys)
        local = configparser.ConfigParser(interpolation=None)
        local.read_string(tree['ageofai/ageofai.ini'].decode())
        self.assertEqual(local['general']['enabled'], '1')
        for group in ['patches', 'random_map', 'ai_base']:
            if group in local:
                self.assertFalse(set(keys).intersection(local[group]))
        self.assertIn('ai_easy', local)
        self.assertIn('ai_hard', local)
        self.assertNotIn('autotest', local)

    def test_stage(self):
        exp = self.expansion()
        old = files(exp)
        subprocess.run([sys.executable, '-IB', layout.__file__, self.package, '--data', self.data,
                        '--out', self.out, '--aoc', '--pt-rate', '20'], check=True, capture_output=True)
        self.assertEqual((self.out / 'config.ini').read_text(),
                         '[Mods]\nArt of Conquest = 1\nAge of AI = 1\n[Game]\nMin PTs per Second = 20\nMax PTs per Second = 20\n')
        copy = self.data / 'Mods' / ai
        self.assertEqual(files(copy), files(self.package))
        self.assertFalse((copy / 'ageofai.dylib').samefile(self.package / 'ageofai.dylib'))
        self.assertEqual(files(exp), old)
        with self.assertRaises(ValueError):
            layout.stage(self.package, self.data, self.work / 'new', True)
        self.assertFalse((self.work / 'new').exists())

    def test_base_linux(self):
        raw = self.raw.with_suffix('.so')
        write(raw, image)
        pkg = layout.package(raw, self.work / 'linux/mods').parent
        copy = layout.stage(pkg, self.data, self.out)
        self.assertEqual((self.out / 'config.ini').read_text(), '[Mods]\nAge of AI = 1\n')
        self.assertEqual((copy / 'ageofai.so').read_bytes(), image)
        self.assertFalse((copy / 'ageofai.dylib').exists())

    def test_refusals(self):
        with self.assertRaises((OSError, ValueError)):
            layout.stage(self.package, self.data, self.out, True)
        exp = self.expansion()
        for path in [exp / 'Data/DB/dbcivpowers.dat', exp / 'data.lua', self.package / 'ageofai/setup.eeai',
                     self.package / 'Strings/0409.txt', self.package / 'ageofai/personalities/mod/system.eeai']:
            old = path.read_bytes()
            path.unlink()
            with self.assertRaises((OSError, ValueError)):
                layout.stage(self.package, self.data, self.out, True)
            write(path, old)
        self.assertFalse(self.out.exists())
        self.assertFalse((self.data / 'Mods' / ai).exists())
        write(self.out / 'config.ini', b'original')
        with self.assertRaises(ValueError):
            layout.stage(self.package, self.data, self.out, True)
        self.assertEqual((self.out / 'config.ini').read_bytes(), b'original')

    def test_preserve_build(self):
        old = files(self.package)
        for bad in (b'no program', image * 2, image.replace(b'empire-earth', b'ee-aoc')):
            write(self.raw, bad)
            with self.assertRaises(ValueError):
                layout.package(self.raw, self.mods)
            self.assertEqual(files(self.package), old)
        write(self.raw, image + b'new')
        self.assertEqual(layout.package(self.raw, self.mods).read_bytes(), image + b'new')
        write(self.package / 'ageofai/ageofai_log.csv', b'keep')
        with self.assertRaises(ValueError):
            layout.package(self.raw, self.mods)
        self.assertEqual((self.package / 'ageofai/ageofai_log.csv').read_bytes(), b'keep')

    def test_identity(self):
        desc = self.package / 'mod.ini'
        before = desc.read_bytes()
        for key in (b'Native = ageofai', b'Id = grille.ageofai', b'ageofai/personalities/mod/*.eeai'):
            write(desc, before.replace(key, key + b'X'))
            with self.assertRaises(ValueError):
                layout.stage(self.package, self.data, self.out)
        write(desc, before)
        write(self.mods / 'openee64/mod.ini', before)
        with self.assertRaisesRegex(ValueError, 'prior raw'):
            layout.package(self.raw, self.mods)
        self.assertFalse(self.out.exists())

    def test_copy_boundaries(self):
        link = self.data / 'Mods'
        link.symlink_to(self.mods, target_is_directory=True)
        with self.assertRaises(ValueError):
            layout.stage(self.package, self.data, self.out)
        link.unlink()
        long_data = self.work / ('a' * 185)
        long_data.mkdir()
        with self.assertRaisesRegex(ValueError, 'MAX_PATH'):
            layout.stage(self.package, long_data, self.out)
        write(self.package / 'ageofai/personalities/mod/prompt.eeai', b'x' * ((1 << 20) + 1))
        with self.assertRaisesRegex(ValueError, 'synced file set'):
            layout.stage(self.package, self.data, self.out)
        self.assertFalse(self.out.exists())


if __name__ == '__main__':
    unittest.main()
