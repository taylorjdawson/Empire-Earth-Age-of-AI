"""Run with python -IB tests/test_openee64.py. See docs/handoffs/a2-treaty-income.md for the arm64 control."""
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
        import ee
        import gen_openee64 as gen
        import xbuild
        import override_texts
        reader = Path(os.environ['A2_READER']).resolve()
        sys.path.insert(0, str(reader / 'docs/age-of-ai'))
        import inventory
        sys.path.remove(str(reader / 'tools'))
        self.assertEqual(inventory.ROOT, reader)
        self.assertEqual(ee.ROOT, gen.ROOT)
        self.assertEqual(subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=reader, text=True).strip(),
                         '70ff4c986d87cafe8e4a491fb31d0f7fca6e89f9')
        control = json.loads(Path(os.environ['A2_CONTROL']).read_text())
        self.assertEqual(control['ai'], 'ca262ebb8298e121622ead26906a79ef2c777b84')
        self.assertEqual(control['engine'], 'f2d4f692618623cd7fe6969ea10104463d30d8cb')
        t = xbuild.Target(gen.TARGET)
        out = t.out / 'game'
        symbol = '_ZN8EEPlayer19AddGatheredResourceEll'
        marks = json.loads((out / 'overridable.json').read_text())
        self.assertEqual([e for e in marks if e['name'] != symbol], control['marks'])
        self.assertEqual([e for e in marks if e['name'] == symbol], [
            {'name': symbol, 'kind': 'simulation', 'signature': 'void (ptr, i64, i64)',
             'unit': 'Empire Earth/Player/EEPlayer.cpp'}])
        self.assertEqual(inventory.probe_hash(out), (out / 'gather-credit.sha256').read_text())

        def generate():
            env = dict(os.environ, OPENEE64_BUILD='unused-windows-build')
            subprocess.run([sys.executable, '-IB', gen.__file__], cwd=ROOT, env=env, check=True,
                           stdout=subprocess.DEVNULL)
            return {f.name: sha256(f.read_bytes()).hexdigest() for f in gen.OUT.iterdir() if f.is_file()}

        self.assertEqual(generate(), generate())
        ee.set_game('ee')
        override_texts.use_itanium()
        third = gen.ROOT / 'src/ThirdParty'
        inc = [xbuild.COMPAT, gen.ROOT / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb']
        plat = xbuild.posix_module(t, out, gen.MOD, inc, ['-O1'])
        self.assertEqual(set(plat.exported), set(control['exports']) | {symbol, symbol + '$base', symbol + '$slot'})
        self.assertEqual(sha256((out / 'overridable.json').read_bytes()).hexdigest(),
                         'b83ae01c45b67e4cd1994e67cf86f6db2e1637680eafe6336ab657c813e749b8')
        symbols = ''.join('_' + n + '\n' for n in sorted(plat.exported))
        self.assertEqual(sha256(symbols.encode()).hexdigest(),
                         '6fc96d5f8a611301bfa0499c7efaaf67a968ee3b4dc8ade2b5d119bc0610b1ed')
        texts = check.compile_ir(plat, gen.MOD, 2)
        self.assertEqual(len(texts), 55)
        result = inventory.inventory(plat, gen, texts, {}, [])
        gaps = result['problems']
        self.assertFalse(gaps['c_abi'] or gaps['missing_next'] or gaps['external_cpp'] or gaps['external_c'])
        self.assertFalse(gaps['bad_next'] or gaps['unmarked'] or gaps['ambiguous_marks'] or gaps['missing_exports'])
        gathered = result['targets']['EEPlayer::AddGatheredResource']
        self.assertEqual(gathered['definitions'], {symbol: ('void (ptr, i64, i64)', 'api/player.cpp')})
        self.assertEqual(gathered['next'], {symbol: 'api/player.cpp'})
        self.assertEqual(gaps['no_override'], control['problems']['no_override'])
        for name, old in control['targets'].items():
            expected = {n: tuple(pair) for n, pair in old['definitions'].items()}
            self.assertEqual(result['targets'][name]['definitions'], expected, name)
        for kind in ('missing', 'left_out', 'manual'):
            self.assertLessEqual(set(result['stubs'][kind]), set(control['stubs'][kind]))
            key = kind + '_calls'
            self.assertLessEqual(gaps[key].keys(), control['problems'][key].keys())
        pending = {n for n, reason, *_ in gen.tsv('dropped.tsv') if reason.startswith('unbound:')}
        self.assertEqual(set(result['other_externals']), set(control['other_externals']) - {'stock_add_gathered'})
        self.assertEqual(pending, set(control['problems']['unbound']) - {'stock_add_gathered'})
        self.assertEqual(len(pending), 6)
        self.assertLessEqual(pending, set(result['other_externals']))
        self.assertEqual(gaps['missing_calls'].keys(), control['problems']['missing_calls'].keys()
                         - {'player_get_tribute_fee', 'player_stock_add', 'ee_player_stock_add', 'tile_is_space'})
        self.assertNotIn('tile_is_space', result['stubs']['missing'])
        self.assertIn('ai/defence.c:dock_sail_tile', result['direct_calls']['tile_is_space'])
        self.assertIn('engine/mapgen.c:mg_kind', result['direct_calls']['tile_is_space'])
        self.assertEqual(gaps['left_out_calls'].keys(), control['problems']['left_out_calls'].keys()
                         - {'patch_human_stock_add'})
        calls = result['direct_calls']
        self.assertEqual(calls['patch_gathered_resource'], ['ai/econ.c:econ_install'])
        self.assertNotIn('stock_add_gathered', calls)
        self.assertNotIn('share_taken', check.inspect_ir(texts, plat)[3])  # indirect, only at the gather entry
        for name in ('player_get_tribute_fee', 'player_stock_add'):
            self.assertIn('ai/treaty.c:share_taken', calls[name])
            self.assertNotIn(name, result['stubs']['missing'])
        self.assertIn('ai/founding.c:found_own_ok', result['direct_calls']['player_get_stock'])
        with redirect_stdout(io.StringIO()):
            self.assertFalse(check.check(texts, plat, gen.MOD))


if __name__ == '__main__':
    unittest.main()
