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


def caller_groups(blockers):
    """Count distinct bindings by direct C caller, preserving shared names in each area."""
    groups = {}
    for name, sites in blockers.items():
        for site in sites:
            source, _ = site.split(':', 1)
            area = source.partition('/')[0]
            groups.setdefault(area, {}).setdefault(name, set()).add(site)
    return groups


def report_callers(gaps):
    for key in ('missing_calls', 'left_out_calls'):
        groups = caller_groups(gaps[key])
        print(key, 'by caller (overlap allowed)', {k: len(groups[k]) for k in sorted(groups)})
        for name, sites in sorted(groups.get('ai', {}).items()):
            print('  AI', name, '<-', ', '.join(sorted(sites)))


class CallerReport(unittest.TestCase):
    def test_shared_and_duplicate_calls(self):
        blockers = {'a': ['ai/x.c:first', 'ai/x.c:first', 'ai/y.c:second', 'test/z.c:check'],
                    'b': ['test/z.c:check'], 'c': ['eeaimod.c:install']}
        groups = caller_groups(blockers)
        self.assertEqual(groups['ai'], {'a': {'ai/x.c:first', 'ai/y.c:second'}})
        self.assertEqual(set(groups['test']), {'a', 'b'})
        self.assertEqual(groups['eeaimod.c'], {'c': {'eeaimod.c:install'}})
        self.assertEqual(caller_groups({}), {})


class NativePaths(unittest.TestCase):
    def test_missing_bridge_or_guard(self):
        targets = {'EEFormation::Arrange', 'EEActiveGroup::MakeSlotGoal'}
        calls = {
            'native_launch_attack_group': {'ag_launch'},
            'EECPAGTask::SetUnit': {'native_launch_attack_group'},
            'EECPCombatStrategy::Reset': {'native_launch_attack_group'},
            'EECPCombatManager::IsValidTask': {'native_launch_attack_group'},
            'EECPAttackCommander::CreateGroupFromStrategy': {'native_launch_attack_group'},
            '_ZL18formationInstalledv': targets,
            'patch_formation_slots': {'groupmove_install'},
            'patch_formation_goals': {'groupmove_install'},
            'fo_track_goal': {'fo_goal_ready'},
        }
        self.assertFalse(check.manual_fallbacks(calls, targets, str))
        for name in calls:
            broken = dict(calls, **{name: {'unrelated'}})
            expected = 'ag_launch' if name.startswith(('native_', 'EECP')) else 'patch_formation_slots'
            self.assertEqual(check.manual_fallbacks(broken, targets, str), {expected}, name)
        for name in targets:
            self.assertEqual(check.manual_fallbacks(calls, targets - {name}, str), {'patch_formation_slots'})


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

    def test_windows_nullary_overload(self):
        names = {'?unit': 'public: virtual long __cdecl A::ResearchNode(class Unit *)',
                 '?plain': 'public: virtual long __cdecl A::ResearchNode(void)',
                 '?const': 'public: virtual long __cdecl A::ResearchNode(void) const'}
        def windows():
            return bindings.Bindings('', [{'name': n} for n in names], names.get)
        self.assertEqual(windows().select('A::ResearchNode()'), '?plain')
        names['?another'] = 'long A::ResearchNode()'
        with self.assertRaisesRegex(SystemExit, 'found 2'):
            windows().select('A::ResearchNode()')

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
        # Five new typed entries, plus the earlier gather hook. Preserve the
        # entire ordered baseline and require every added symbol exactly once.
        extra = {
            '_ZN26EECPIntelligencePlayerFile9CountUnitEP16EEComputerPlayerP6EEUnitb':
                ('ai', 'i1 (ptr, ptr, ptr, i1)', 'AI Thread/EECPIntelligence.cpp'),
            '_Z23EEExitAfterConfirmationv': ('simulation', 'void ()', 'UI Events/EEUIEMainGameOptionsEvents.cpp'),
            '_ZN8EEPlayer10CreditKillEP6EEUnitl': ('simulation', 'void (ptr, ptr, i64)', 'Player/EEPlayer.cpp'),
            '_Z21EESortEscapeAttackersP13EEComplexUnitRNSt3__16vectorIP6EEUnitNS1_9allocatorIS4_EEEE':
                ('ai', 'void (ptr, ptr)', 'User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp'),
            '_Z20EEGetDamageTagPointsP15EEGraphicObjectml':
                ('presentation', 'ptr (ptr, i64, i64)', 'Data Pre-Loading Thread/EEGraphicObject.cpp'),
        }
        added = set(extra) | {symbol}
        self.assertEqual([e for e in marks if e['name'] not in added], control['marks'])
        for name, (kind, signature, unit) in extra.items():
            self.assertEqual([e for e in marks if e['name'] == name], [
                dict(name=name, kind=kind, signature=signature, unit='Empire Earth/' + unit)])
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
        new_exports = {name + suffix for name in added for suffix in ('', '$base', '$slot')}
        self.assertEqual(set(plat.exported), set(control['exports']) | new_exports)
        self.assertEqual(sha256((out / 'overridable.json').read_bytes()).hexdigest(),
                         '08f460d7d9a47ecad91ee61a21dd27cc883fdc6a05e7810374ff5a729e8eddbe')
        symbols = ''.join('_' + n + '\n' for n in sorted(plat.exported))
        self.assertEqual(sha256(symbols.encode()).hexdigest(),
                         '60ac85da1a5c593132da20300fe58a25b2312c7287be14fb7e78cf222ad228d4')
        texts = check.compile_ir(plat, gen.MOD, 2)
        self.assertEqual(len(texts), 55)
        result = inventory.inventory(plat, gen, texts, {}, [])
        gaps = result['problems']
        report_callers(gaps)
        for key in ('missing_calls', 'left_out_calls'):
            self.assertFalse(caller_groups(gaps[key]).get('ai'), key)
        self.assertFalse(gaps['c_abi'] or gaps['missing_next'] or gaps['external_cpp'] or gaps['external_c'])
        self.assertFalse(gaps['bad_next'] or gaps['unmarked'] or gaps['missing_exports'])
        # The historical reader groups overloads by qualified name. Check both
        # marks against the host and require the classic no-argument slot only.
        research = 'EETechTreeNode::ResearchNode'
        self.assertEqual(gaps['ambiguous_marks'], [research])
        classic = '_ZN14EETechTreeNode12ResearchNodeEv'
        with_unit = '_ZN14EETechTreeNode12ResearchNodeEP13EEComplexUnit'
        tech = result['targets'][research]
        self.assertEqual({m['name']: m['signature'] for m in tech['marks']},
                         {classic: 'i64 (ptr)', with_unit: 'i64 (ptr, ptr)'})
        self.assertEqual(tech['definitions'], {classic: ('i64 (ptr)', 'api/gen/tech.cpp')})
        self.assertEqual(tech['next'], {classic: 'api/gen/tech.cpp'})
        self.assertEqual(tech['installers'], ['patch_tech_grant'])
        self.assertCountEqual(result['targets']['EEUnitClass::ActionChanged']['installers'],
                              ['patch_carrier_idle', 'patch_move_goal'])
        self.assertEqual(result['targets']['EECPUnitManager::StartProduction']['installers'], ['patch_train_town'])
        gathered = result['targets']['EEPlayer::AddGatheredResource']
        self.assertEqual(gathered['definitions'], {symbol: ('void (ptr, i64, i64)', 'api/player.cpp')})
        self.assertEqual(gathered['next'], {symbol: 'api/player.cpp'})
        self.assertFalse(gaps['no_override'])
        additions = {
            'EECPUnitManager::Update': 'api/ai_managers.cpp',
            'EECPPersonnel::UnloadTransport': 'api/unit.cpp',
            'EECPResourceManager::FerryGatherers': 'api/unit.cpp',
            'EEComplexUnit::SetGoal': 'api/unit.cpp',
            'RTSMiniMap::Ping': 'api/unit.cpp',
            'RTSUnit::FreeNode': 'api/unit.cpp',
            'EEUnit::TakeHit': 'api/unit.cpp',
            'EEActiveGroup::MakeSlotGoal': 'api/formation.cpp',
            'EEUUTargetSearch::IsCandidate': 'api/attack.cpp',
            'EEComplexUnit::FleeAfterCalamity': 'api/unit.cpp',
            'EEUnitClass::ActionChanged': 'api/unit.cpp',
            'EECPCivilizationManager::RepairBuildings': 'api/unit.cpp',
            'EECPIntelligencePlayerFile::CountUnit': 'api/ai_managers.cpp',
            'EEPlayer::CreditKill': 'api/player.cpp',
            'EEExitAfterConfirmation': 'api/game.cpp',
            'EESortEscapeAttackers': 'api/attack.cpp',
            'EEGetDamageTagPoints': 'api/engine_display.cpp',
        }
        self.assertEqual(set(result['targets']), set(control['targets']) | set(additions) |
                         {'EEPlayer::AddGatheredResource', research})
        for name, old in control['targets'].items():
            if name in additions:
                self.assertFalse(old['definitions'], name)
                continue
            expected = {n: tuple(pair) for n, pair in old['definitions'].items()}
            if name == 'EECPUnitManager::GetWantedCitizens':
                # Preserve the marked symbol and ABI when replacing the generated wrapper.
                (entry, (signature, unit)), = expected.items()
                self.assertEqual(unit, 'api/gen/ai_managers.cpp')
                expected[entry] = (signature, 'api/ai_managers.cpp')
                self.assertEqual(result['targets'][name]['next'], {entry: 'api/ai_managers.cpp'})
            self.assertEqual(result['targets'][name]['definitions'], expected, name)
        for name, unit in additions.items():
            target = result['targets'][name]
            mark, = target['marks']
            self.assertEqual(target['definitions'], {mark['name']: (mark['signature'], unit)}, name)
            self.assertEqual(target['next'], {mark['name']: unit}, name)
        # The historical reader always flags these two names. Inspect the compiled paths as well.
        self.assertEqual(set(gaps['manual_calls']), {'ag_launch', 'patch_formation_slots'})
        overrides, labels, _, edges, _ = check.inspect_ir(texts, plat)
        self.assertEqual(len(overrides), 127)
        self.assertLessEqual(set(extra), overrides)
        self.assertEqual(overrides, labels)
        targets = {override_texts.demangled(n) for n in overrides}
        self.assertFalse(check.manual_fallbacks(edges, targets, override_texts.demangled))
        for kind in ('missing', 'left_out', 'manual'):
            self.assertLessEqual(set(result['stubs'][kind]), set(control['stubs'][kind]))
            key = kind + '_calls'
            self.assertLessEqual(gaps[key].keys(), control['problems'][key].keys())
        pending = {n for n, reason, *_ in gen.tsv('dropped.tsv') if reason.startswith('unbound:')}
        bound = {'stock_add_gathered', 'ui_form_place', 'ui_form_set_design_size', 'ui_form_show',
                 'ui_label_measure', 'edit_box_center_text'}
        # The native town is a function-local static. These three libc++abi calls
        # guard its initialization. The native research log no longer reads a stack frame.
        guards = {'__cxa_guard_acquire', '__cxa_guard_release', '__cxa_guard_abort'}
        expected_externals = set(control['other_externals']) - bound - {'llvm.frameaddress.p0'}
        # The libc++ sort in the large-range path emits a trailing-zero intrinsic.
        # Require that it is local to this adapter and lowers without a runtime import.
        intrinsic = 'llvm.cttz.i64'
        self.assertEqual(set(result['other_externals']), expected_externals | guards | {intrinsic})
        self.assertEqual([unit for unit, ir in texts.items() if '@' + intrinsic in ir], ['api/attack.cpp'])
        assembly = subprocess.check_output(['clang', '-arch', 'arm64', '-S', '-x', 'ir', '-', '-o', '-'],
                                           input=texts['api/attack.cpp'], text=True)
        self.assertNotIn(intrinsic, assembly)
        host_imports = set(subprocess.check_output(['nm', '-uj', out / 'empire-earth'], text=True).splitlines())
        for guard in guards:
            self.assertIn('_' + guard, host_imports)
            self.assertEqual(set(result['direct_calls'][guard]), {'api/ai_managers.cpp:native_training_town'})
        self.assertEqual(pending, {'ui_control_vtable_copy'})
        self.assertLessEqual(pending, set(result['other_externals']))
        removed = {'player_get_tribute_fee', 'player_stock_add', 'ee_player_stock_add', 'tile_is_space',
                   'unload_site', 'unload_from_rm', 'game_attack_alert', 'game_op_delete',
                   'ui_font_numbers', 'ui_font_title', 'ui_control_change_font', 'edit_box_set_rectangle',
                   'edit_box_set_text', 'edit_text', 'edit_box_set_caret', 'edit_box_tabbed_to',
                   'edit_box_select_text', 'player_get_next_pop_cap', 'player_set_next_pop_cap',
                   'goal_get_dest_z', 'goal_set_dest_z', 'goal_is_heal',
                   'target_ok', 'target_search_get_unit', 'target_search_get_player',
                   'diplomacy_rows', 'diplomacy_row_civ', 'unit_town', 'town_set_id', 'patch_move_goal',
                   'unit_cast_done', 'unit_rest', 'unit_after_cast', 'ee_computer_player_goal_done', 'unload_site_at',
                   'patch_exit_confirm', 'dmg_model_damage_points', 'dmg_model_map_at'}
        self.assertEqual(gaps['missing_calls'].keys(), control['problems']['missing_calls'].keys() - removed)
        self.assertNotIn('tile_is_space', result['stubs']['missing'])
        self.assertIn('ai/defence.c:dock_sail_tile', result['direct_calls']['tile_is_space'])
        self.assertIn('engine/mapgen.c:mg_kind', result['direct_calls']['tile_is_space'])
        self.assertEqual(gaps['left_out_calls'].keys(), control['problems']['left_out_calls'].keys()
                         - {'patch_human_stock_add', 'patch_shore_to_unload', 'patch_unload_ctor',
                            'patch_slot_goal', 'patch_attack_alert', 'patch_goalset_read', 'patch_unit_node_free',
                            'patch_target_ok', 'patch_cp_goal_done', 'patch_tech_grant', 'patch_train_town',
                            'patch_cast_done', 'patch_repair_goal', 'patch_intel_file_hp', 'patch_damage_points',
                            'patch_kill_stat', 'patch_range_sort'})
        calls = result['direct_calls']
        for name in ('player_get_next_pop_cap', 'player_set_next_pop_cap'):
            self.assertNotIn(name, result['stubs']['missing'])
            self.assertEqual(set(calls[name]), {'ai/econ.c:pop_cap_tick'})
        for name in ('goal_get_dest_z', 'goal_set_dest_z', 'goal_is_heal'):
            self.assertNotIn(name, result['stubs']['missing'])
            self.assertIn('ai/heroes.c:' + ('heroes_tick' if name == 'goal_is_heal' else 'hr_restale'), calls[name])
        for caller, functions in {
            'ai/diplo.c:diplo_screen_vassals': ('diplomacy_rows', 'diplomacy_row_civ'),
            'ai/carriers.c:carriers_install': ('patch_carrier_idle',),
            'ai/econ.c:econ_install': ('native_training_town', 'patch_train_town', 'town_set_id', 'patch_tech_grant'),
            'ai/econ.c:hook_train_town': ('unit_town',),
            'ai/attack.c:attack_install': ('patch_move_goal', 'patch_repair_goal', 'patch_range_sort'),
            'ai/intel.c:intel_install': ('patch_intel_file_hp',),
            'ai/diplo.c:diplo_install': ('patch_kill_stat', 'patch_exit_confirm'),
            'ai/defence.c:defence_install': ('patch_damage_points',),
            'ai/attack.c:hook_repair_goal': ('native_discard_repair_goal',),
            'ai/holy.c:holy_install': ('patch_cast_done',),
            'ai/holy.c:hook_cast_done': ('unit_rest', 'unit_cast_done'),
            'ai/heroes.c:heroes_tick': ('unit_after_cast',),
        }.items():
            for name in functions:
                self.assertIn(caller, calls[name], name)
                self.assertNotIn(name, result['stubs']['missing'])
                self.assertNotIn(name, result['stubs']['left_out'])
        for name in ('target_ok', 'target_search_get_unit', 'target_search_get_player'):
            self.assertNotIn(name, result['stubs']['missing'])
            self.assertEqual(calls[name], ['game/world.c:hook_target_ok'])
        self.assertEqual(calls['patch_target_ok'], ['game/world.c:target_skip_add'])
        self.assertEqual(calls['native_launch_attack_group'], ['ai/attack.c:ag_launch'])
        self.assertIn('ai/army.c:outdated_attack', calls['ag_launch'])
        self.assertEqual(calls['patch_formation_goals'], ['engine/groupmove.c:groupmove_install'])
        for name in ('patch_idle_unload', 'patch_ferry_gatherers', 'patch_goalset_read'):
            self.assertEqual(calls[name], ['ai/landing.c:landing_install'])
        self.assertEqual(calls['patch_gathered_resource'], ['ai/econ.c:econ_install'])
        self.assertNotIn('stock_add_gathered', calls)
        self.assertNotIn('share_taken', edges)  # indirect, only at the gather entry
        for name in ('player_get_tribute_fee', 'player_stock_add'):
            self.assertIn('ai/treaty.c:share_taken', calls[name])
            self.assertNotIn(name, result['stubs']['missing'])
        self.assertIn('ai/founding.c:found_own_ok', result['direct_calls']['player_get_stock'])
        with redirect_stdout(io.StringIO()):
            self.assertFalse(check.check(texts, plat, gen.MOD))


if __name__ == '__main__':
    unittest.main()
