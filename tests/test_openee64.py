"""Run with python -IB tests/test_openee64.py. Set OPENEE64 and OPENEE64_TARGET for engine tests."""
from contextlib import redirect_stdout
from hashlib import sha256
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts/build'))
import openee64_bindings as bindings
import openee64_check as check

ENGINE = os.environ.get('OPENEE64')
if ENGINE:
    sys.path.insert(0, str(Path(ENGINE) / 'tools'))


def table(symbols):
    entries = [{'name': n, 'signature': 'void (ptr, i64)'} for n in symbols]
    return bindings.Bindings('macos-arm64', entries, symbols.get,
                             {s + suffix for s in symbols for suffix in ('', '$base')})


class Selection(unittest.TestCase):
    def test_full_signature(self):
        b = table({'_Z1': 'A::Order(long)', '_Z2': 'A::Order(unsigned long)',
                   '_Z3': 'A::Order(long) const', '_Z4': 'A::Order(long&)'})
        self.assertEqual(b.select('A::Order(unsigned long)'), '_Z2')
        self.assertEqual(b.select('A::Order(long) const'), '_Z3')
        self.assertEqual(b.select('A::Order(long &)'), '_Z4')
        self.assertEqual(b.next_label('A::Order(long)'), 'EE_MOD_DECORATED("", "_Z1$next")')
        with self.assertRaisesRegex(SystemExit, 'found 0'):
            b.select('A::Order(int)')

    def test_library_namespace_never_picks_first(self):
        a = 'A::Order(std::__1::pair<int, long>)'
        b = 'A::Order(std::pair<int,long>)'
        self.assertEqual(table({'_Z1': a}).select(b), '_Z1')
        with self.assertRaisesRegex(SystemExit, 'found 2'):
            table({'_Z1': a, '_Z2': b}).select(b)

    def test_reject_invalid_metadata(self):
        with self.assertRaisesRegex(SystemExit, 'invalid Itanium'):
            table({'?Order@@': 'Order()'})
        with self.assertRaisesRegex(SystemExit, 'base export'):
            bindings.Bindings('macos-arm64', [{'name': '_Z1', 'signature': 'void ()'}], None, {'_Z1'})
        with self.assertRaisesRegex(SystemExit, 'unsupported'):
            bindings.load('macos-typo', None)

    def test_windows_uses_own_build(self):
        with tempfile.TemporaryDirectory() as folder, patch.dict(sys.modules, {
                'undname': SimpleNamespace(undname=lambda name: 'public: void __cdecl A::Order(long)')}):
            root = Path(folder)
            (root / 'exe/lib').mkdir(parents=True)
            (root / 'exe/lib/overridable.json').write_text('[{"name":"?Order@A@@"}]')
            self.assertEqual(bindings.load('', root).next_label('A::Order(long)'), '"?Order@A@@$next"')


@unittest.skipUnless(ENGINE, 'set OPENEE64 for the engine ABI tests')
class Lowering(unittest.TestCase):
    def test_return_type_and_parameter_width(self):
        plat = SimpleNamespace(marked=[{'name': '_Z1fl', 'signature': 'i32 (i64)'}], exported={'_Z1fl'})
        for wrong in ('define ptr @_Z1fl(i64 %0) {', 'define i32 @_Z1fl(i32 %0) {'):
            with self.assertRaisesRegex(SystemExit, 'signature'):
                check.inspect_ir({'bad.cpp': wrong}, plat)

    def test_darwin_prefix_and_c_linkage(self):
        plat = SimpleNamespace(marked=[], exported=set())
        ir = r'@"\01__Z1fv$next" = external global ptr, align 8'
        texts = {'a.cpp': ir + '\ndefine ptr @shore(ptr %0) {', 'b.c': 'declare !dbg !123 i32 @shore(ptr)'}
        texts['adapters.c'] = 'declare void @Sleep(i32)\ndeclare void @_Z1fv()'
        _, labels, conflicts, _, external = check.inspect_ir(texts, plat)
        self.assertEqual(external, {'Sleep', '_Z1fv'})
        self.assertEqual(labels, {'_Z1fv'})
        self.assertEqual(conflicts, {'shore': ['i32 (ptr)', 'ptr (ptr)']})
        with self.assertRaisesRegex(SystemExit, 'Mach-O'):
            check.inspect_ir({'a.cpp': ir.replace('__Z', '_Z')}, plat)


@unittest.skipUnless(ENGINE and os.environ.get('OPENEE64_TARGET') == 'macos-arm64',
                     'set OPENEE64_TARGET=macos-arm64 for the A2 control')
class Arm64Control(unittest.TestCase):
    def test_real_generation(self):
        # Only use the inventory's read-only IR comparison. Its diagnostic generator and
        # compile retries would mask regressions in the production generator.
        import gen_openee64 as gen
        import xbuild
        import override_texts
        sys.path.insert(0, str(gen.ROOT / 'docs/age-of-ai'))
        import inventory
        control = json.loads((gen.ROOT / 'build/a2-inventory.json').read_text())
        self.assertEqual(control['ai'], '00166b3715e0dd40fb9b91caa3e5bdd9b4685e69')
        self.assertEqual(control['engine'], '9a60716f21e50d35fa4853d861a6694c535b6311')
        t = xbuild.Target(gen.TARGET)
        out = t.out / 'game'
        self.assertEqual(inventory.probe_hash(out), (out / 'a2-probe.sha256').read_text())
        self.assertEqual(sha256((out / 'overridable.json').read_bytes()).hexdigest(), control['marks_sha256'])

        def generate():
            env = dict(os.environ, OPENEE64_BUILD='unused-windows-build')
            subprocess.run([sys.executable, '-IB', gen.__file__], cwd=ROOT, env=env, check=True,
                           stdout=subprocess.DEVNULL)
            return {f.name: sha256(f.read_bytes()).hexdigest() for f in gen.OUT.iterdir() if f.is_file()}

        self.assertEqual(generate(), generate())
        import ee
        ee.set_game('ee')
        override_texts.use_itanium()
        third = gen.ROOT / 'src/ThirdParty'
        inc = [xbuild.COMPAT, gen.ROOT / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb']
        plat = xbuild.posix_module(t, out, gen.MOD, inc, ['-O1'])
        symbols = ''.join('_' + n + '\n' for n in sorted(plat.exported))
        self.assertEqual(sha256(symbols.encode()).hexdigest(), control['exports_sha256'])
        texts = check.compile_ir(plat, gen.MOD, 4)
        self.assertEqual(len(texts), 55)
        result = inventory.inventory(plat, gen, texts, {}, [])
        gaps = result['problems']
        self.assertFalse(gaps['c_abi'] or gaps['missing_next'] or gaps['external_cpp'] or gaps['external_c'])
        self.assertEqual(set(gaps['bad_next']), {'_ZN13EEGameOptions16GetMapDimensionsERlS0_',
                                                '_ZN21EECivilizationManager12ApplyUpgradeEtl'})
        self.assertEqual(gaps['no_override'], control['problems']['no_override'])
        for name, old in control['targets'].items():
            expected = {n: tuple(pair) for n, pair in old['definitions'].items()}
            self.assertEqual(result['targets'][name]['definitions'], expected, name)
        for kind in ('missing', 'left_out', 'manual'):
            self.assertLessEqual(set(result['stubs'][kind]), set(control['stubs'][kind]))
            key = kind + '_calls'
            self.assertLessEqual(gaps[key].keys(), control['problems'][key].keys())
        pending = {n for n, reason, *_ in gen.tsv('dropped.tsv') if reason.startswith('unbound:')}
        self.assertEqual(set(result['other_externals']) - set(control['other_externals']), pending)
        self.assertEqual(len(pending), 7)
        self.assertIn('stock_add_gathered', pending)
        self.assertIn('ai/treaty.c:share_taken', result['direct_calls']['stock_add_gathered'])
        self.assertIn('ai/founding.c:found_own_ok', result['direct_calls']['player_get_stock'])
        with redirect_stdout(io.StringIO()):
            self.assertFalse(check.check(texts, plat, gen.MOD))


if __name__ == '__main__':
    unittest.main()
