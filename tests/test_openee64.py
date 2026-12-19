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


# First match owns a shared binding. Keep its other call sites visible so
# a change made for one feature can be verified against the others.
ENGINE_AREAS = {
    'camera-audio': ('camera', 'display', 'sound', 'quake_shake'),
    'draw-records': ('collect', 'drawlist', 'render'),
    'clipping': ('editor', 'terrain', 'stat_graphs', 'cards', 'build_menu', 'mapgen_dialog', 'mapgen_button'),
    'simulation': ('aim', 'asg_queue', 'buildretry', 'civ_powers', 'data_order', 'energy_walls', 'game_strings',
                   'godmode', 'ground_change', 'groupmove', 'herd_area', 'map_file', 'map_sizes', 'mapgen',
                   'mp_block', 'mp_settings', 'playername', 'pop_limit', 'reload', 'select', 'type_fixes', 'walls'),
}


def engine_work(blockers):
    work = {area: {} for area in ENGINE_AREAS}
    for name, sites in sorted(caller_groups(blockers).get('engine', {}).items()):
        areas = set()
        for site in sites:
            source = site.split(':', 1)[0].removeprefix('engine/').removesuffix('.c')
            for area, prefixes in ENGINE_AREAS.items():
                if source.startswith(prefixes):
                    areas.add(area)
                    break
            else:
                raise ValueError('unassigned engine source ' + source)
        owner = next(area for area in ENGINE_AREAS if area in areas)
        if name == 'transform_orient' and 'simulation' in areas:
            owner = 'simulation'  # mapgen supplies the shared transform
        work[owner][name] = sorted(set(blockers[name]))
    return work


def report_callers(gaps):
    for key in ('missing_calls', 'left_out_calls'):
        groups = caller_groups(gaps[key])
        print(key, 'by caller (overlap allowed)', {k: len(groups[k]) for k in sorted(groups)})
        work = engine_work(gaps[key])
        print(key, 'by engine owner', {area: len(entries) for area, entries in work.items()})
        if os.environ.get('A2_ENGINE_CALLS') == '1':
            for area, entries in work.items():
                for name, sites in entries.items():
                    print('  ENGINE', area, key, name, '<-', ', '.join(sites))
        for name, sites in sorted(groups.get('ai', {}).items()):
            print('  AI', name, '<-', ', '.join(sorted(sites)))


class CallerReport(unittest.TestCase):
    def test_required_native_calls(self):
        calls = check.REQUIRED_CALLS
        self.assertFalse(check.binding_gaps(calls, set()))
        for name, sites in calls.items():
            self.assertEqual(check.binding_gaps(calls, {name}), {name})
            for site in sites:
                broken = {**calls, name: sites - {site}}
                self.assertEqual(check.binding_gaps(broken, set()), {name})

    def test_engine_ownership(self):
        shared = ['engine/editor_orders.c:go', 'engine/camera.c:move', 'test/screen.c:run']
        work = engine_work({'mouse': shared + shared, 'other': ['test/a.c:probe'],
                            'rotate': ['engine/mapgen.c:place'], 'image': ['engine/collect.c:draw'],
                            'edit': ['engine/editor_place.c:add']})
        self.assertEqual(work['camera-audio'], {'mouse': sorted(shared)})
        self.assertEqual(list(work['simulation']), ['rotate'])
        self.assertEqual(list(work['draw-records']), ['image'])
        self.assertEqual(list(work['clipping']), ['edit'])
        self.assertEqual(sum(map(len, work.values())), 4)
        with self.assertRaisesRegex(ValueError, 'unassigned'):
            engine_work({'x': ['engine/unclaimed.c:x']})

    def test_shared_and_duplicate_calls(self):
        blockers = {'a': ['ai/x.c:first', 'ai/x.c:first', 'ai/y.c:second', 'test/z.c:check'],
                    'b': ['test/z.c:check'], 'c': ['eeaimod.c:install']}
        groups = caller_groups(blockers)
        self.assertEqual(groups['ai'], {'a': {'ai/x.c:first', 'ai/y.c:second'}})
        self.assertEqual(set(groups['test']), {'a', 'b'})
        self.assertEqual(groups['eeaimod.c'], {'c': {'eeaimod.c:install'}})
        self.assertEqual(caller_groups({}), {})


class NativePaths(unittest.TestCase):
    def test_pane_path(self):
        host = {check.PANE_SETTER}
        calls = {
            'ds_cut_controls': {'ds_place_rows', 'ds_place_items', 'ds_tl_place', 'ds_amt_open', 'ds_amt_hide'},
            'ds_cut_in': {'ds_cut_controls'},
            'native_ui_pane_clip': {'ds_cut_in'},
            check.PANE_SETTER: {'native_ui_pane_clip'},
        }
        self.assertFalse(check.pane_gaps(calls, host))
        self.assertEqual(check.pane_gaps(calls, set()), host)
        for name, sites in calls.items():
            for site in sites:
                self.assertEqual(check.pane_gaps({**calls, name: sites - {site}}, host), {name})
        for name in check.RETAIL_DRAW:
            self.assertEqual(check.pane_gaps({**calls, name: {'ds_cut_in'}}, host), {name})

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


# Compare the event groups separately so a new overloaded function cannot
# displace one of the existing entries in the manifest.
MODULE_ENTRIES = {
    '_ZN15EEGraphicObject17AcquireMediaModelERK12EEMediaModel':
        ('presentation', 'ptr (ptr, ptr)', 'Empire Earth/Data Pre-Loading Thread/EEGraphicObject.cpp'),
    '_ZN15EEEffectManager6UpdateEv':
        ('simulation', 'void (ptr)', 'Empire Earth/Graphics Thread/EEEffectManager.cpp'),
    '_Z21EEAirplaneCrashEffectP15EEEffectManagerP6EEUnitP15EEGraphicEffect':
        ('simulation', 'i64 (ptr, ptr, ptr)', 'Empire Earth/Physics Thread/EEPMAirplane.cpp'),
    '_Z21EEAirplaneCrashSplashP15EEEffectManagerR9GE3DPointP15EEGraphicEffect':
        ('simulation', 'i64 (ptr, ptr, ptr)', 'Empire Earth/Physics Thread/EEPMAirplane.cpp'),
    '_Z23EEHelicopterCrashEffectP15EEEffectManagerP6EEUnitP15EEGraphicEffect':
        ('simulation', 'i64 (ptr, ptr, ptr)', 'Empire Earth/Physics Thread/EEPMHelicopter.cpp'),
    '_Z23EEHelicopterCrashSplashP15EEEffectManagerR9GE3DPointP15EEGraphicEffect':
        ('simulation', 'i64 (ptr, ptr, ptr)', 'Empire Earth/Physics Thread/EEPMHelicopter.cpp'),
    '_Z23EECreateUnitDeathEffectP15EEEffectManagerP6EEUnitP15EEGraphicEffect':
        ('simulation', 'void (ptr, ptr, ptr)', 'Empire Earth/Units/EEUnit.cpp'),
}
PASS_UI = {
    'EEDrawChatName', 'EEE2DParticle::DrawPass6', 'EEE3DDisease::DrawPass5', 'EEE3DHurricane::DrawPass6',
    'EEE3DParticle::DrawPass6', 'EEE3DRain::DrawPass6', 'EEE3DSnow::DrawPass6', 'EEE3DVirus::DrawPass5',
    'EEE3DWaterSplash::DrawPass6', 'EEModGetText', 'EERenderObject::PickFrameUnit',
    'EERenderObject::PickFrameUnits', 'EERenderObject::PrepareFrameTerrain', 'EESaveDonePop',
    'EEUIManager::DisplayMessage', 'GEModel::PrepareTransforms',
}
PASS_SIM = {
    'EEUseGiganticPathSectors',
    'EECanHeal', 'EEComplexUnit::IsPassableBy', 'EEFindMissileLocation', 'EEFindShotLocation',
    'EEGroupMarkerLimitReached', 'EEMStartLoading::Execute', 'EEPhysics::RunSimulationTick',
    'EEPlayer::IsAlliedWith', 'EESeedGameRandom', 'EEUCGate::AreEnemiesNear', 'EEUCGate::IsPasserNear',
    'EEUGHealUnit::Work', 'EEWorld::AddTeam', 'EEWorld::CheckGameOver', 'EEWorld::RebuildTeams',
    'EEWorld::SetDiplomaticStance', 'NEWaitForSendTick', 'RTSWaitForTimerTick',
}
PASS_AI = {
    'EECPUnitManager::BalanceProduction',
}
CONTROL_UI = {
    'EEReleaseSceneEffects',
    'EEAllowCameraRotation', 'EEApplyQuakeCamera', 'EECameraEyeHeight', 'EECameraGroundZ',
    'EECanShowCommands', 'EECursorGroundZ', 'EEEditorOpeningMode', 'EEFreeCameraTurn',
    'EERenderObject::FillGhostRecord', 'EERenderObject::PrepareRecordPools', 'EEUICUnitIconBar::DrawTextA',
    'EEUICUnitIconBar::Update', 'EEUIEDisableMouseMove::ProcessEvent', 'EEUIEMSEMultiPlayer::ProcessEvent',
    'EEUIEReturnToHomeRotation::ProcessEvent', 'EEUIERotateCamera::ProcessEvent',
    'EEUIESPELearningScenarios::ProcessEvent', 'EEUIESPELoadGame::ProcessEvent',
    'EEUIESPERandomMap::ProcessEvent', 'EEUIFMGStatusButton::DrawTextA',
    'EEUIFScenarioEditor::DrawBackground', 'EEUseFreeCameraFloor', 'EEUseFreeCameraRange',
    'EEUserInterface::ResizeGameScreen', 'RTSFrameIdleDelay', 'UIEditBox::UpdateKeyboard', 'UIManager::Pop',
    'UIManager::PopTo', 'UIManager::Push', 'UIManager::SwapForm',
}
CONTROL_SIM = {
    'EEClient::ProcessLocalUserInput', 'EECliffTileTexture', 'EEComputerPlayerLeaving', 'EEComputerSlotColor',
    'EEDiscardOrderSelection', 'EEEditorColorSet', 'EEEditorWaterColorSet', 'EEHerd::Update', 'EELoadCliffs',
    'EELoadTileTexture', 'EEMAddAndRemoveUnitsFromSelectedGroup::Execute',
    'EEMAddUnitsToSelectedGroup::Execute', 'EEMSelectUnits::Execute', 'EEMUnselectAllUnits::Execute',
    'EEMap::UpdateCliffs', 'EEPlaceWallLink', 'EERemoveCliffTile', 'EESEUICCommandUnits::MouseMove',
    'EESEUICCommandUnits::MouseRButtonUp', 'EESelectClickedUnit', 'EEServer::ProcessLocalUserInput',
    'EEUICUnitIconBar::MouseLButtonUp', 'EEUICUnitIconBar::MouseRButtonUp', 'EEUIFScenarioEditor::Open',
    'RTSMap::Raise',
}
PRESENTATION = {
    'SEConductor::SetMusicFolder', 'SEMixer::PlayChannel', 'SEMixer::SetChannelSample', 'SEMixer::SetSampleVolume',
    'SESoundManager::Play', 'SESoundManager::PlayAndReturnReferencedNode', 'SESoundManager::SetMaxChannels',
    'EEGraphics::RenderTo', 'EERenderObject::WalkVisibleTiles',
}
SIMULATION = {
    'EEParseCommandLine', 'EELoadGameFromCommandLine', 'WriteSaveGame', 'EEGameStateLoader::Load',
    'EELoadGameStateMemory', 'EEPlayer::ExecuteLocalSelection', 'EEMSelectUnits::PackUnits',
    'EEMap::PaintTerrainRect', 'EEMap::PaintEditorColors', 'EEInstallTerrainPalette', 'EEEditorCanPlant',
    'EEPreviewEditorPlacement', 'LoadSavedGameFile', 'EEAUndo::Virtual4', 'EEARedo::Virtual4',
    *('EESEA' + action + '::Virtual4' for action in (
        'CreateBlankMap', 'CreateRandomMap', 'MoveUnit', 'PaintArea', 'PaintElevation',
        'PaintMoutains', 'PaintTerrain', 'PlaceGate', 'PlaceWall', 'RotateUnits')),
}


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
        # Seventeen typed entries, plus the earlier gather hook. Preserve the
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
            '_Z16EEGetCameraRangel':
                ('presentation', 'float (i64)', 'Empire Earth/EECameraControl.cpp'),
            '_ZN15EEUIEGrabScroll12ProcessEventEP6UIFormP8UIEntity':
                ('presentation', 'i64 (ptr, ptr, ptr)', 'UI Events/EEUIEScrollZoomEvents.cpp'),
            '_ZN19EEUIEKeyboardScroll12ProcessEventEP6UIFormP8UIEntity':
                ('presentation', 'i64 (ptr, ptr, ptr)', 'UI Events/EEUIEScrollZoomEvents.cpp'),
            '_ZN15EEUIEHotKeyZoom12ProcessEventEP6UIFormP8UIEntity':
                ('presentation', 'i64 (ptr, ptr, ptr)', 'UI Events/EEUIEScrollZoomEvents.cpp'),
            '_Z14EEPruneSummaryP6UGraph':
                ('presentation', 'void (ptr)', 'UI Events/EEUIEPostGameSummaryEvents.cpp'),
            '_Z16EECombineSummaryP6UGraphPKS_S0_':
                ('presentation', 'void (ptr, ptr, ptr)', 'UI Events/EEUIEPostGameSummaryEvents.cpp'),
            '_ZN14EEUIEWheelZoom12ProcessEventEP6UIFormP8UIEntity':
                ('presentation', 'i64 (ptr, ptr, ptr)', 'UI Events/EEUIEWheelZoom.cpp'),
            '_ZN23EEUIEMGDisplayDiplomacy12ProcessEventEP6UIFormP8UIEntity':
                ('presentation', 'i64 (ptr, ptr, ptr)', 'UI Events/EEUIEMainGameEvents.cpp'),
            '_Z18EECreateEditorFormP9UIManager':
                ('presentation', 'ptr (ptr)', 'User Interface Thread/EEUIManager.cpp'),
            '_Z20EEAppendSummaryPointP12UGraphSeriesRK8U2DPointIlE':
                ('presentation', 'void (ptr, ptr)', 'User Interface Thread/EEUIPGSLineGraph.cpp'),
            '_Z14EEResizeEditorP15EEUserInterfacemm':
                ('presentation', 'void (ptr, i64, i64)', 'User Interface Thread/EEUserInterface.cpp'),
            '_ZN11EERandomMap10InitializeERK10FSFileSpec':
                ('simulation', 'i64 (ptr)', 'Random Map/EERandomMap.cpp'),
        }
        override_texts.use_itanium()
        passes = {e['name']: override_texts.demangled(e['name']) for e in marks
                  if override_texts.demangled(e['name']) in PASS_UI | PASS_SIM | PASS_AI}
        self.assertEqual(len(passes), 36)
        self.assertEqual(len(marks), 667)
        module = {e['name']: (e['kind'], e['signature'], e['unit']) for e in marks
                  if e['name'] in MODULE_ENTRIES}
        self.assertEqual(module, MODULE_ENTRIES)
        prior_marks = [e for e in marks if e['name'] not in module]
        self.assertEqual(sha256((json.dumps(prior_marks, indent=1) + '\n').encode()).hexdigest(),
                         '2a0766567d865830c218837ca1531f5da2a35d9361de338a43d62f0c8c7fec22')
        for kind, names in [('presentation', PASS_UI), ('simulation', PASS_SIM), ('ai', PASS_AI)]:
            self.assertEqual({passes[e['name']] for e in marks if e['name'] in passes and e['kind'] == kind}, names)
        old_marks = [e for e in prior_marks if e['name'] not in passes]
        self.assertEqual(sha256((json.dumps(old_marks, indent=1) + '\n').encode()).hexdigest(),
                         '80c6b9aa6c3c14ef5d249fae409e6f4665f88b135aec7fcddbc15d3cf16ae7b1')
        controls = {e['name']: override_texts.demangled(e['name']) for e in marks
                    if override_texts.demangled(e['name']) in CONTROL_UI | CONTROL_SIM}
        self.assertEqual(len(controls), 56)
        self.assertEqual(len(old_marks), 624)
        for kind, names in [('presentation', CONTROL_UI), ('simulation', CONTROL_SIM)]:
            self.assertEqual({controls[e['name']] for e in marks if e['name'] in controls and e['kind'] == kind}, names)
        before = [e for e in old_marks if e['name'] not in controls]
        self.assertEqual(sha256((json.dumps(before, indent=1) + '\n').encode()).hexdigest(),
                         'de42c7c66e288f3c7edd064a1a22b0731651a03884f95c9dfd6b63469ddf6b92')
        events = {e['name']: override_texts.demangled(e['name']) for e in marks
                  if override_texts.demangled(e['name']) in PRESENTATION | SIMULATION}
        self.assertEqual(len(events), 34)
        self.assertEqual(len(before), 568)
        for kind, names in [('presentation', PRESENTATION), ('simulation', SIMULATION)]:
            self.assertEqual({events[e['name']] for e in marks if e['name'] in events and e['kind'] == kind}, names)
        previous = [e for e in before if e['name'] not in events]
        self.assertEqual(sha256((json.dumps(previous, indent=1) + '\n').encode()).hexdigest(),
                         'dc88d43c606ad4ba71aa3c0e604c21a7adf3a2498a21f9b268a6e8328fdb3b1f')
        added = set(extra) | {symbol} | set(events) | set(controls) | set(passes) | set(module)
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
        new_exports.update({check.SUBGROUP_POP, check.PANE_SETTER, '_Z13UIGetPaneClipv'})
        new_exports.add('_Z31EEFindDisplayedGameOptionChoice18EEGameOptionChoicelRm')
        new_exports.update({
            '_ZN14GEModelManager12AcquireModelERK7UStringRNSt3__13mapImlNS3_4lessImEENS3_9allocatorINS3_4pairIKmlEEEEEEPFbP7GEModelPvESG_',
            '_ZN14GEModelManager17LoadModelInternalERK7UStringRNSt3__13mapImlNS3_4lessImEENS3_9allocatorINS3_4pairIKmlEEEEEEbPFbP7GEModelPvESG_',
        })
        self.assertEqual(set(plat.exported), set(control['exports']) | new_exports)
        self.assertEqual(sha256((out / 'overridable.json').read_bytes()).hexdigest(),
                         '610f6d362bab47befd1d906940a73b8e39a301b2a4d11a0297e34e51b02c8fe9')
        symbols = ''.join('_' + n + '\n' for n in sorted(plat.exported))
        self.assertEqual(sha256(symbols.encode()).hexdigest(),
                         '1049c5a1411c3c9adaf886438844de49577a6b862bc2a48e46c3636eb0ac5fe6')
        texts = check.compile_ir(plat, gen.MOD, 2)
        self.assertEqual(len(texts), 69)
        result = inventory.inventory(plat, gen, texts, {}, [])
        gaps = result['problems']
        report_callers(gaps)
        for key in ('missing_calls', 'left_out_calls'):
            groups = caller_groups(gaps[key])
            for area in ('ai', 'screens', 'eeaimod.c'):
                self.assertFalse(groups.get(area), (area, key))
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
            'EEE3DFarm::DrawPass2': 'api/render_farm.cpp',
            'EEE3DFarm::Step': 'api/render_farm.cpp',
            'EEAScroll::Update': 'api/engine_display.cpp',
            'EEAScroll::Virtual4': 'api/engine_display.cpp',
            'EEAllowCameraRotation': 'api/ui.cpp',
            'EEApplyQuakeCamera': 'api/engine_display.cpp',
            'EECameraEyeHeight': 'api/ui.cpp',
            'EECameraGroundZ': 'api/engine_display.cpp',
            'EECanShowCommands': 'api/player.cpp',
            'EEClient::ProcessLocalUserInput': 'api/messages.cpp',
            'EECliffTileTexture': 'api/map.cpp',
            'EEComputerPlayerLeaving': 'api/world.cpp',
            'EEComputerSlotColor': 'api/world.cpp',
            'EECursorGroundZ': 'api/engine_display.cpp',
            'EEDiscardOrderSelection': 'api/player.cpp',
            'EEEditorColorSet': 'api/map.cpp',
            'EEEditorOpeningMode': 'api/ui.cpp',
            'EEEditorWaterColorSet': 'api/map.cpp',
            'EEFreeCameraTurn': 'api/ui.cpp',
            'EEHerd::Update': 'api/unit.cpp',
            'EELoadCliffs': 'api/map.cpp',
            'EELoadTileTexture': 'api/map.cpp',
            'EEMAddAndRemoveUnitsFromSelectedGroup::Execute': 'api/gen/messages.cpp',
            'EEMAddUnitsToSelectedGroup::Execute': 'api/gen/messages.cpp',
            'EEMSelectUnits::Execute': 'api/gen/messages.cpp',
            'EEMUnselectAllUnits::Execute': 'api/gen/messages.cpp',
            'EEMap::UpdateCliffs': 'api/map.cpp',
            'EEPlaceWallLink': 'api/unit.cpp',
            'EEReleaseSceneEffects': 'api/render_effect_queues.cpp',
            'EERemoveCliffTile': 'api/map.cpp',
            'EERenderObject::FillGhostRecord': 'api/render_fill.cpp',
            'EERenderObject::PrepareRecordPools': 'api/render_fill.cpp',
            'EESEUICCommandUnits::MouseMove': 'api/ui.cpp',
            'EESEUICCommandUnits::MouseRButtonUp': 'api/gen/editor.cpp',
            'EEScrollEdges': 'api/engine_display.cpp',
            'EESelectClickedUnit': 'api/player.cpp',
            'EEServer::ProcessLocalUserInput': 'api/messages.cpp',
            'EEUICUnitIconBar::DrawTextA': 'api/ui.cpp',
            'EEUICUnitIconBar::MouseLButtonUp': 'api/gen/ui_forms.cpp',
            'EEUICUnitIconBar::MouseRButtonUp': 'api/gen/ui_forms.cpp',
            'EEUICUnitIconBar::Update': 'api/ui.cpp',
            'EEUIEDisableMouseMove::ProcessEvent': 'api/ui.cpp',
            'EEUIEMSEMultiPlayer::ProcessEvent': 'api/ui.cpp',
            'EEUIEReturnToHomeRotation::ProcessEvent': 'api/ui.cpp',
            'EEUIERotateCamera::ProcessEvent': 'api/ui.cpp',
            'EEUIESPECampaign::ProcessEvent': 'api/ui.cpp',
            'EEUIESPECivCampaign::ProcessEvent': 'api/ui.cpp',
            'EEUIESPELearningScenarios::ProcessEvent': 'api/ui.cpp',
            'EEUIESPELoadGame::ProcessEvent': 'api/ui.cpp',
            'EEUIESPEMainMenu::ProcessEvent': 'api/ui.cpp',
            'EEUIESPERandomMap::ProcessEvent': 'api/ui.cpp',
            'EEUIFMGStatusButton::DrawTextA': 'api/gen/ui_forms.cpp',
            'EEUIFScenarioEditor::DrawBackground': 'api/ui.cpp',
            'EEUIFScenarioEditor::Open': 'api/gen/editor.cpp',
            'EEUseFreeCameraFloor': 'api/ui.cpp',
            'EEUseFreeCameraRange': 'api/ui.cpp',
            'EEUserInterface::ResizeGameScreen': 'api/ui.cpp',
            'RTSFrameIdleDelay': 'api/engine_display.cpp',
            'RTSMap::Raise': 'api/map.cpp',
            'UIEditBox::UpdateKeyboard': 'api/ui.cpp',
            'UIManager::Pop': 'api/ui.cpp',
            'UIManager::PopTo': 'api/ui.cpp',
            'UIManager::Push': 'api/ui.cpp',
            'UIManager::SwapForm': 'api/ui.cpp',
            'EEARedo::Virtual4': 'api/gen/editor.cpp',
            'EEAUndo::Virtual4': 'api/gen/editor.cpp',
            'EEEditorCanPlant': 'api/gen/editor.cpp',
            'EEGameStateLoader::Load': 'api/game.cpp',
            'EEGraphics::RenderTo': 'api/engine_display.cpp',
            'EEInstallTerrainPalette': 'api/map.cpp',
            'EELoadGameFromCommandLine': 'api/game.cpp',
            'EELoadGameStateMemory': 'api/game.cpp',
            'EEMSelectUnits::PackUnits': 'api/game.cpp',
            'EEMap::PaintEditorColors': 'api/gen/map.cpp',
            'EEMap::PaintTerrainRect': 'api/gen/map.cpp',
            'EEMiniMap::RedrawRect': 'api/gen/map.cpp',
            'EEParseCommandLine': 'api/game.cpp',
            'EEPlayer::ExecuteLocalSelection': 'api/game.cpp',
            'EEPreviewEditorPlacement': 'api/unit.cpp',
            'EERenderObject::WalkVisibleTiles': 'api/render_walk.cpp',
            'EESEACreateBlankMap::Virtual4': 'api/gen/editor.cpp',
            'EESEACreateRandomMap::Virtual4': 'api/gen/editor.cpp',
            'EESEADeleteUnit::Virtual4': 'api/gen/editor.cpp',
            'EESEAMoveUnit::Virtual4': 'api/gen/editor.cpp',
            'EESEAPaintArea::Virtual4': 'api/gen/editor.cpp',
            'EESEAPaintElevation::Virtual4': 'api/gen/editor.cpp',
            'EESEAPaintMoutains::Virtual4': 'api/gen/editor.cpp',
            'EESEAPaintTerrain::Virtual4': 'api/gen/editor.cpp',
            'EESEAPlaceGate::Virtual4': 'api/gen/editor.cpp',
            'EESEAPlaceUnit::Virtual4': 'api/gen/editor.cpp',
            'EESEAPlaceWall::Virtual4': 'api/gen/editor.cpp',
            'EESEARotateUnits::Virtual4': 'api/gen/editor.cpp',
            'LoadSavedGameFile': 'api/ui.cpp',
            'SEConductor::SetMusicFolder': 'api/engine_sound.cpp',
            'SEMixer::PlayChannel': 'api/engine_sound.cpp',
            'SEMixer::SetChannelSample': 'api/engine_sound.cpp',
            'SEMixer::SetSampleVolume': 'api/engine_sound.cpp',
            'SESoundManager::Play': 'api/engine_sound.cpp',
            'SESoundManager::PlayAndReturnReferencedNode': 'api/engine_sound.cpp',
            'SESoundManager::SetMaxChannels': 'api/engine_sound.cpp',
            'WriteSaveGame': 'api/game.cpp',
            'EEAppendSummaryPoint': 'api/summary.cpp',
            'EECombineSummary': 'api/summary.cpp',
            'EECreateEditorForm': 'api/ui.cpp',
            'EEGetCameraRange': 'api/engine_display.cpp',
            'EEPruneSummary': 'api/summary.cpp',
            'EERandomMap::Initialize': 'api/random_map.cpp',
            'EEResizeEditor': 'api/ui.cpp',
            'EEUIEGrabScroll::ProcessEvent': 'api/ui.cpp',
            'EEUIEHotKeyZoom::ProcessEvent': 'api/ui.cpp',
            'EEUIEKeyboardScroll::ProcessEvent': 'api/ui.cpp',
            'EEUIEMGDisplayDiplomacy::ProcessEvent': 'api/ui.cpp',
            'EEUIEWheelZoom::ProcessEvent': 'api/ui.cpp',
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
        current = {
            'EECPResourceManager::SendToGather': 'api/ai_managers.cpp',
            'EECPUnitManager::BalanceProduction': 'api/ai_managers.cpp',
            'EECanHeal': 'api/neutral.cpp',
            'EEComplexUnit::IsPassableBy': 'api/neutral.cpp',
            'EEComplexUnit::StartReloadTimer': 'api/simulation_state.cpp',
            'EEDrawChatName': 'api/ui.cpp',
            'EEE2DParticle::DrawPass6': 'api/render_passes.cpp',
            'EEE3DDisease::DrawPass5': 'api/render_passes.cpp',
            'EEE3DHurricane::DrawPass6': 'api/render_passes.cpp',
            'EEE3DParticle::DrawPass6': 'api/render_passes.cpp',
            'EEE3DRain::DrawPass6': 'api/render_passes.cpp',
            'EEE3DSnow::DrawPass6': 'api/render_passes.cpp',
            'EEE3DVirus::DrawPass5': 'api/render_passes.cpp',
            'EEE3DWaterSplash::DrawPass6': 'api/render_passes.cpp',
            'EEFindMissileLocation': 'api/simulation_state.cpp',
            'EEFindShotLocation': 'api/simulation_state.cpp',
            'EEGroupMarkerLimitReached': 'api/simulation_state.cpp',
            'EEMStartLoading::Execute': 'api/messages.cpp',
            'EEModGetText': 'api/simulation_state.cpp',
            'EEPhysics::RunSimulationTick': 'api/world.cpp',
            'EEPlayIntroMovies': 'api/world.cpp',
            'EEPlayer::IsAlliedWith': 'api/neutral.cpp',
            'EERenderObject::PickFrameUnit': 'api/render_passes.cpp',
            'EERenderObject::PickFrameUnits': 'api/render_passes.cpp',
            'EERenderObject::PrepareFrameTerrain': 'api/render_passes.cpp',
            'EESaveDonePop': 'api/messages.cpp',
            'EESeedGameRandom': 'api/world.cpp',
            'EEUCGate::AreEnemiesNear': 'api/neutral.cpp',
            'EEUCGate::IsPasserNear': 'api/neutral.cpp',
            'EEUGHealUnit::Work': 'api/neutral.cpp',
            'EEUIManager::DisplayMessage': 'api/setup.cpp',
            'EEUseGiganticPathSectors': 'api/simulation_state.cpp',
            'EEWorld::AddTeam': 'api/neutral.cpp',
            'EEWorld::CheckGameOver': 'api/world.cpp',
            'EEWorld::RebuildTeams': 'api/neutral.cpp',
            'EEWorld::SetDiplomaticStance': 'api/neutral.cpp',
            'GEModel::PrepareTransforms': 'api/render_passes.cpp',
            'NEWaitForSendTick': 'api/game.cpp',
            'RTSWaitForTimerTick': 'api/game.cpp',
        }
        loading = {
            'EEAirplaneCrashEffect': 'api/aircraft_effects.cpp',
            'EEAirplaneCrashSplash': 'api/aircraft_effects.cpp',
            'EEHelicopterCrashEffect': 'api/aircraft_effects.cpp',
            'EEHelicopterCrashSplash': 'api/aircraft_effects.cpp',
            'EEEffectManager::Update': 'api/effect_lifetime.cpp',
            'EECreateUnitDeathEffect': 'api/effect_lifetime.cpp',
            'EEGraphicObject::AcquireMediaModel': 'api/media_load.cpp',
        }
        additions.update(loading)
        additions.update(current)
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
        self.assertEqual(len(overrides), 286)
        self.assertEqual({override_texts.demangled(n) for n in module}, set(loading))
        self.assertLessEqual(set(module), overrides)
        prior_exports = ''.join(n + '\n' for n in sorted(overrides - set(module)))
        self.assertEqual(sha256(prior_exports.encode()).hexdigest(),
                         'c3b1beda655b197fae1ee60b4e91ac3f46f80fea5a53f4ebd6b76b442b9dc39a')
        introduced = {n for n in overrides if override_texts.demangled(n) in current}
        self.assertEqual(len(introduced), 39)
        earlier = ''.join(n + '\n' for n in sorted(overrides - set(module) - introduced))
        self.assertEqual(sha256(earlier.encode()).hexdigest(),
                         '9842c4ae3c1f75d65acedf6795748cbddd18d829f4708f3fd5b4ee10a636b277')
        self.assertLessEqual(set(extra) | set(events) | set(controls), overrides)
        self.assertEqual(overrides, labels)
        inherited = {'EEE3DFarm::DrawPass2', 'EEE3DFarm::Step',
                     'EEAScroll::Update', 'EEAScroll::Virtual4', 'EEScrollEdges',
                     'EEUIESPEMainMenu::ProcessEvent', 'EEUIESPECampaign::ProcessEvent',
                     'EEUIESPECivCampaign::ProcessEvent'}
        reused = {name for name in overrides if override_texts.demangled(name) in inherited}
        self.assertEqual(len(reused), 8)
        # Require every override from 432c2a15 as well as the 64 additions.
        prior = ''.join(n + '\n' for n in sorted(overrides - set(module) - introduced - set(controls) - reused))
        self.assertEqual(sha256(prior.encode()).hexdigest(),
                         'eda6d0c2d223f47201bca12913c21d92f880cd485dc85a1dc5f2c978445af849')
        targets = {override_texts.demangled(n) for n in overrides}
        self.assertFalse(check.manual_fallbacks(edges, targets, override_texts.demangled))
        for kind in ('missing', 'left_out', 'manual'):
            self.assertLessEqual(set(result['stubs'][kind]), set(control['stubs'][kind]))
            key = kind + '_calls'
            self.assertLessEqual(gaps[key].keys(), control['problems'][key].keys())
        # Mac startup must not consume retail clock offsets or re-enter
        # the first parser through the 32-bit callbacks.
        self.assertFalse({'game_clock_ptr_at', 'game_clock_offset', 'patch_parse_cmdline',
                          'patch_load_saved', 'parse_cmdline', 'load_saved'} & edges.keys())
        pending = {n for n, reason, *_ in gen.tsv('dropped.tsv') if reason.startswith('unbound:')}
        bound = {'ui_control_vtable_copy', 'stock_add_gathered', 'ui_form_place', 'ui_form_set_design_size', 'ui_form_show',
                 'ui_label_measure', 'edit_box_center_text'}
        # The native town and editor palette are function-local statics. These calls
        # guard their initialization. The native research log no longer reads a stack frame.
        guards = {'__cxa_guard_acquire', '__cxa_guard_release', '__cxa_guard_abort'}
        expected_externals = set(control['other_externals']) - bound - {'llvm.frameaddress.p0'}
        # Archive ordering now happens before packaging. Its old runtime
        # path was the last user of the C locale uppercase helper.
        self.assertNotIn('__toupper', result['other_externals'])
        expected_externals.discard('__toupper')
        # Only the folded wall extension builder used this intrinsic.
        expected_externals.discard('llvm.maxnum.f64')
        self.assertFalse({'wx_caps', 'wx_make'} & edges.keys())
        # Test allocation operators with a standalone arm64 SDK link probe.
        # No module objects or game code enter the probe.
        allocation = {'_ZnamRKSt9nothrow_t': 'native_tree_list', '_ZdaPvm': 'native_tree_delete',
                      '_ZdaPvRKSt9nothrow_t': 'native_tree_list'}
        # The host render list uses libc++ stable sort for both record types.
        sort_allocation = {'_ZdlPvSt11align_val_t', '_ZnwmRKSt9nothrow_t'}
        action_allocation = {'_ZdlPvRKSt9nothrow_t', '_ZnwmRKSt9nothrow_t'}
        with tempfile.TemporaryDirectory() as folder:
            probe = Path(folder) / 'allocation-probe'
            # The picker reserves the host unordered set. The map label builder appends a string.
            runtime = {
                '_ZNSt3__112__next_primeEm': 'api/render_walk.cpp',
                '_ZNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEE6appendEPKc': 'api/simulation_state.cpp',
            }
            subprocess.run(['clang++', '-arch', 'arm64', '-mmacosx-version-min=11.0',
                            *['-Wl,-u,_' + name for name in sorted(set(allocation) | sort_allocation | action_allocation | set(runtime) | {'snprintf'})], '-x', 'c++', '-', '-o', probe],
                           input='int main() {}', text=True, check=True)
            imports = subprocess.check_output(['nm', '-uj', probe], text=True).splitlines()
            self.assertIn('_snprintf', imports)
            callers = set(result['direct_calls']['snprintf'])
            callers.remove('api/ui.cpp:text_set_number')
            callers.remove('api/ui.cpp:_ZL14keepPlayerNameP6UIForm')
            callers.remove('api/ui.cpp:_Z14EEDrawChatNameP6UIFormRK11GERectangleP6GETextP9UIControl')
            for symbol_name, unit in runtime.items():
                self.assertIn('_' + symbol_name, imports)
                self.assertEqual({site.split(':')[0] for site in result['direct_calls'][symbol_name]}, {unit})
            caller, = callers
            self.assertTrue(caller.startswith('api/ui.cpp:') and 'addEditorControl' in caller, caller)
            for name, site in allocation.items():
                self.assertIn('_' + name, imports)
                expected = {'api/hooks_render.cpp:' + site}
                if name == '_ZnamRKSt9nothrow_t':
                    expected.add('api/render_effect_queues.cpp:native_create_queues')
                    expected.add('api/effect_lifetime.cpp:native_effect_pose')
                if name == '_ZdaPvm':
                    expected.add('api/render_effect_queues.cpp:native_destroy_queues')
                self.assertEqual(set(result['direct_calls'][name]), expected)
            for name in sort_allocation | action_allocation:
                self.assertIn('_' + name, imports)
                sites = list(result['direct_calls'][name])
                if name in action_allocation:
                    sites.remove('api/ui_events.cpp:se_random_map_new')
                if name not in sort_allocation:
                    self.assertFalse(sites)
                    continue
                self.assertEqual(len(sites), 2)
                for record in ('EERenderUnit', 'EERenderShadow'):
                    self.assertTrue(any(site.startswith('api/render_maps.cpp:') and record in site for site in sites))
        # Require each LLVM intrinsic to lower locally without a runtime import.
        intrinsics = {'llvm.cttz.i64': 'api/attack.cpp', 'llvm.ceil.f32': 'api/ui.cpp',
                      'llvm.is.fpclass.f32': 'api/engine_display.cpp', 'llvm.ceil.f64': 'api/render_walk.cpp',
                      'llvm.floor.f32': 'api/engine_display.cpp',
                      'llvm.cttz.i8': 'api/render_fill.cpp',
                      'llvm.vector.reduce.or.v2i1': 'api/render_fill.cpp',
                      'llvm.umul.with.overflow.i64': 'api/hooks_render.cpp',
                      'llvm.uadd.with.overflow.i64': 'api/hooks_render.cpp'}
        self.assertEqual(set(result['other_externals']), expected_externals | guards | set(intrinsics) |
                         set(allocation) | sort_allocation | action_allocation | set(runtime) | {'snprintf'})
        owners = {name: {unit} for name, unit in intrinsics.items()}
        owners['llvm.is.fpclass.f32'].add('api/render_passes.cpp')
        owners['llvm.umul.with.overflow.i64'].add('api/effect_lifetime.cpp')
        for intrinsic, units in owners.items():
            self.assertEqual({u for u, ir in texts.items() if '@' + intrinsic in ir}, units)
        for unit in sorted(set.union(*owners.values())):
            assembly = subprocess.check_output(['clang', '-arch', 'arm64', '-S', '-x', 'ir', '-', '-o', '-'],
                                               input=texts[unit], text=True)
            for intrinsic, units in owners.items():
                if unit in units:
                    self.assertNotIn(intrinsic, assembly)
        host_imports = set(subprocess.check_output(['nm', '-uj', out / 'empire-earth'], text=True).splitlines())
        for guard in guards:
            self.assertIn('_' + guard, host_imports)
            self.assertEqual(set(result['direct_calls'][guard]), {
                'api/ai_managers.cpp:native_training_town', 'api/map.cpp:native_editor_color_type'})
        self.assertFalse(pending)
        self.assertFalse(check.pane_gaps(edges, plat.exported))
        self.assertFalse(check.binding_gaps(edges, set(result['other_externals'])))
        self.assertFalse(check.RETAIL_DRAW.intersection(result['other_externals']))
        removed = {'graphics_lock', 'player_get_tribute_fee', 'player_stock_add', 'ee_player_stock_add', 'tile_is_space',
                   'unload_site', 'unload_from_rm', 'game_attack_alert', 'game_op_delete',
                   'ui_font_numbers', 'ui_font_title', 'ui_control_change_font', 'edit_box_set_rectangle',
                   'edit_box_set_text', 'edit_text', 'edit_box_set_caret', 'edit_box_tabbed_to',
                   'edit_box_select_text', 'player_get_next_pop_cap', 'player_set_next_pop_cap',
                   'goal_get_dest_z', 'goal_set_dest_z', 'goal_is_heal',
                   'target_ok', 'target_search_get_unit', 'target_search_get_player',
                   'diplomacy_rows', 'diplomacy_row_civ', 'unit_town', 'town_set_id', 'patch_move_goal',
                   'unit_cast_done', 'unit_rest', 'unit_after_cast', 'ee_computer_player_goal_done', 'unload_site_at',
                   'patch_exit_confirm', 'dmg_model_damage_points', 'dmg_model_map_at',
                   'ui_vt_draw_polygons', 'ui_vt_draw_text',
                   'editor_selection_n', 'editor_selection_unit', 'editor_unit_under_mouse',
                   'eeseuic_command_units_get_press_at', 'unit_halt', 'map_corner_row', 'corner_row_at',
                   'game_asg_queue_pop', 'build_goal_get_0x3c', 'build_goal_save', 'build_goal_set_0x3c', 'map_types_add',
                   'setup_get_start_epoch', 'setup_get_variant', 'transform_orient', 'unit_board', 'unit_set_yaw',
                   'camera_look_at', 'camera_pan', 'camera_yaw', 'editor_is_on', 'game_camera', 'game_camera_fixed_at',
                   'game_cinematic_at', 'game_mouse', 'game_res_h', 'game_res_w', 'game_window', 'input_mouse',
                   'mesh_has_tile', 'mesh_surface_z', 'mesh_z', 'mouse_wheel_notches', 'scroll_setting', 'scroll_speed',
                   'snd_set_max_channels', 'sound_manager', 'sound_mgr_get_cats_begin', 'sound_mgr_get_cats_end',
                   'sound_mgr_get_paused_begin', 'sound_mgr_get_paused_end', 'sound_mgr_get_slots', 'sound_percent',
                   'ui_form_is_game', 'wheel_zoom_free', 'window_get_height', 'window_get_width',
                   'window_set_height', 'window_set_width',
                   'dmg_model_get_shadow_key', 'draw_count', 'draw_record_hp_bars_at', 'draw_record_opacity',
                   'draw_room', 'draw_small_count', 'draw_small_record_opacity', 'draw_small_room', 'drawn_room',
                   'drawn_small_room', 'graphics_anim_key', 'graphics_anim_model', 'graphics_anim_texture',
                   'model_box', 'producing_none', 'show_hidden_mode', 'type_is_path_point', 'vector_clear',
                   'engine_display_bar_records_at', 'engine_display_tree_bar_records_at', 'vector_push_small',
                   'vector_push', 'ui_enter_key_pressed', 'scroll_action_init', 'scroll_get_key', 'scroll_set_key',
                   'set_music_folder', 'unit_type_get_no_slope_rule', 'unit_type_set_no_slope_rule',
                   'building_level_ground', 'mesh_compute_normal', 'mesh_set_z', 'mesh_compute_shorelines'}
        # Exact changes since the 7242c578 checkpoint. Native graph and
        # render-list paths replace the retail calls as a group.
        removed.update({
            'apply_editor_layout', 'bitmap_get_x_scale', 'bitmap_set_xy_scale', 'camera_eye_far_at',
            'camera_far_at', 'camera_lift_reach_set', 'camera_shape_open', 'chat_pick_send', 'chat_type_send',
            'editor_form_init', 'eeuie_grab_scroll_execute', 'eeuie_hot_key_zoom_execute',
            'eeuie_keyboard_scroll_execute', 'eeuie_wheel_zoom_execute', 'eeuiemg_display_diplomacy_execute',
            'engine_display_ambient_sounds_at', 'engine_display_sort_maps_at', 'game_delete',
            'graph_add_series', 'graph_point_at', 'graph_point_get_x', 'graph_point_get_y', 'graph_point_set_x',
            'graph_point_set_y', 'graph_points_new', 'graph_series_at', 'graph_series_construct',
            'graph_series_count', 'graph_series_get_points_begin', 'graph_series_get_points_cap',
            'graph_series_get_points_end', 'graph_series_new', 'graph_series_points',
            'graph_series_set_points_begin', 'graph_series_set_points_cap', 'graph_series_set_points_end',
            'key_scroll_new', 'opacity_consts_now', 'opacity_view_inverse', 'opacity_viewport',
            'physical_model_frame', 'physical_model_lend_model', 'physical_model_model', 'physical_model_new',
            'physical_model_set_frame', 'physical_model_set_scale', 'physical_model_size', 'player_stance_to',
            'ro_units_opacity', 'sort_map_clear', 'sort_map_clear_trees', 'sort_map_insert', 'text_label_new',
            'toggle_perspective_new', 'transform_apply', 'transform_apply_vector', 'transform_assign',
            'transform_identity', 'transform_mul_export', 'transform_scale', 'transform_set_position',
            'tree_has_ambient', 'tree_shift', 'ui_button_set_focused_text_color', 'ui_form_add_ctrl_hotkey',
            'ui_form_add_hotkey', 'ui_form_add_press_hotkey', 'ui_form_get_manager', 'ui_form_new',
            'ui_form_set_form_update_event', 'ui_label_text_set_transparent', 'ui_text_label_set_alignment',
            'uim_create_bitmap_for_scaled_control', 'uim_get_drag_bar', 'uim_get_sb_down_normal',
            'uim_get_sb_down_pressed', 'uim_get_sb_up_normal', 'uim_get_sb_up_pressed', 'unit_dead',
            'unit_graphics', 'unit_holds_food', 'unit_moved', 'unit_rotting', 'units_view_call', 'viewport_far',
            'viewport_near',
        })
        # Native editor, map, startup, rendering and mixer paths since
        # 93115941. Keep the lists exact, including retired retail calls.
        removed.update({
            'check_box_new', 'color_set_slots', 'color_type_size', 'combo_box_append', 'combo_box_new',
            'combo_box_select', 'combo_box_style', 'doppelganger_set_find', 'doppelganger_set_insert',
            'draw_count_at', 'draw_record_list_a_4_at', 'draw_record_list_a_c_at', 'draw_record_list_b_4_at',
            'draw_record_list_b_c_at', 'draw_record_part_models_at', 'draw_record_part_values_at',
            'draw_records', 'draw_small_count_at', 'draw_small_records', 'edit_box_line_new', 'edit_box_new',
            'edit_box_vtable_copy', 'edit_box_vtable_mouse_up', 'editor_get_world_player_count',
            'editor_ground_listeners_at', 'editor_terrain_add_control', 'editor_units_add_control',
            'ee_graphics_screenshot', 'eese_unit_destroy', 'eeuifse_terrain_destroy',
            'engine_display_picker_lock_at', 'engine_display_units_walk_at',
            'engine_display_units_walk_end_at', 'fs_archive_count', 'fs_dir_count', 'fs_main_path',
            'fs_path_add', 'fs_path_of', 'game_clock_offset', 'game_clock_ptr_at', 'game_cos_fpu',
            'ghost_unit_add', 'ghost_units_drop_last', 'ghost_units_set_end', 'ghosts_changed',
            'ghosts_enter', 'ghosts_leave', 'ground_tell', 'load_saved', 'mesh_color', 'mesh_color_sets',
            'mesh_register_color_set', 'mesh_set_color_index', 'mix_channels', 'mix_max_channels', 'mix_rate',
            'mix_set_rate', 'mixer_fn_at', 'original_directory', 'original_volume', 'parse_cmdline',
            'pick_list_grow', 'ro_units_drawn', 'ro_units_fill_doppelganger',
            'ro_units_fill_doppelganger_object', 'ro_units_fill_object', 'scenario_read',
            'se_color_list_add_colors', 'se_color_list_count', 'se_color_list_remove', 'se_color_list_select',
            'se_terrain_color_type_count', 'se_terrain_color_type_pop', 'se_terrain_color_type_push',
            'se_terrain_init', 'se_undo_queue', 'se_unit_delete_by_id', 'se_unit_init', 'se_unit_list_add',
            'sel_pack', 'select_msg_get_ids_begin', 'select_msg_get_ids_end', 'select_msg_init',
            'select_msg_new', 'select_rect', 'terrain_is_cliff', 'terrain_refresh', 'tile_get_doppelgangers',
            'tile_get_doppelgangers_end', 'tile_has_tree', 'tree_consts_now', 'ui_check_box_check',
            'unit_get_goals_end', 'unit_get_goals_first', 'units_walk_of', 'vector_resize',
        })
        removed.update({
            'arc_cos', 'draw_record_destroy', 'draw_record_init', 'dropoff_check', 'editor_camera_patches',
            'editor_elevation_add_control', 'ee_computer_player_destroy',
            'eeuie_disable_mouse_move_execute', 'eeuie_return_to_home_rotation_execute',
            'eeuie_rotate_camera_execute', 'eeuifse_elevation_destroy', 'effect_queue_clear',
            'effect_queues_each', 'energy_wall_at_at', 'energy_wall_gate_end_at', 'energy_wall_get_links',
            'energy_wall_points_at', 'energy_wall_set_links', 'engine_display_bar_ids_at',
            'engine_display_circle_mode_at', 'engine_display_hover_name_at',
            'engine_display_hover_record_at', 'engine_display_music_counts_at',
            'engine_display_pick_list_at', 'engine_display_show_labels_at', 'engine_display_ui_record_at',
            'fill_consts_now', 'fs_spec_free', 'fs_spec_init', 'game_free_camera_at', 'gate_class_of',
            'gather_msg_make', 'ghost_lift', 'ghost_lock', 'ghost_record_cells', 'ghost_record_heights',
            'ghost_record_push', 'ghost_record_size', 'ghost_record_tile', 'ghost_records', 'ground_point',
            'group_contains', 'herd_get_area', 'herd_set_area', 'herd_update', 'icon_bar_get_drawn_begin',
            'icon_bar_get_drawn_end', 'icon_bar_get_health_begin', 'icon_bar_get_health_end',
            'icon_bar_get_icons_begin', 'icon_bar_get_icons_end', 'icon_bar_set_health_end',
            'icon_bar_set_icons_end', 'load_msg_set_vtable', 'map_tile_lit', 'marker_place',
            'msg_changes_nothing', 'object_release', 'patch_server_send', 'patch_stats_epoch_end',
            'pick_entry_get_unit', 'pick_list_entry', 'player_civ_attributes', 'player_name_wstring',
            'player_panel_is_human_ret_at', 'player_unselect_all', 'polygons_get_count',
            'rasterizer_create_polygon_array', 'rasterizer_create_vertex_array', 'repair_msg_make',
            'se_elevation_init', 'se_random_map_new', 'select_these_send', 'select_unit_msg_send',
            'server_order_seq_add', 'settings_save', 'space_buttons_apart', 'stats_epoch_last', 'text_new',
            'text_set_number', 'tile_make_cliff', 'tnl_vb_sysmem', 'ui_action_queue_own',
            'ui_form_draw_clipped_text', 'ui_panel_again', 'unit_area', 'unit_type_get_has_power',
            'vector_free', 'wall_extend', 'wall_layout', 'wall_line', 'wall_preview', 'world_unit',
        })
        removed.update({'engine_display_get_farm_sway', 'gfx_kind', 'polygons_get_indices',
                        'sound_play_at', 'vertices_point_at'})
        removed.update({
            'ai_turns_refresh', 'area_at', 'camera_action_alloc', 'center_camera_init', 'computer_player_alloc',
            'eeuic_chat_line_clip_at', 'eeuic_chat_line_get_drawn', 'eeuic_chat_line_get_title',
            'eeuic_chat_line_set_title', 'game_tech_setup_flag_at', 'heal_goal_work', 'influence_add',
            'input_msgs_done', 'join_action_new', 'lobby_start', 'new_unit_msg_alloc', 'new_unit_msg_init',
            'patch_reload_stores', 'pause_action_alloc', 'pause_action_init', 'pause_action_vtable',
            'phys_step_hooked_by', 'physics_get_seed', 'player_ai_start', 'player_allied_both',
            'player_set_ai_toggle', 'player_set_color', 'player_set_extra_gold_iron', 'player_tech_researched',
            'resource_mgr_assign_as', 'resource_mgr_get_hunt_begin', 'resource_mgr_get_hunt_end', 'save_action_alloc',
            'save_action_init', 'scen_area_get_point', 'scen_cond_get_attr', 'scen_cond_get_attr2',
            'scen_cond_get_difficulty', 'scen_cond_get_hour', 'scen_cond_get_object', 'scen_cond_get_op',
            'scen_cond_get_player', 'scen_cond_get_player2', 'scen_cond_get_stance', 'scen_cond_get_tech',
            'scen_cond_get_test_difficulty', 'scen_cond_get_test_hour', 'scen_cond_get_time_from',
            'scen_cond_get_time_to', 'scen_cond_get_timed', 'scen_cond_get_trigger', 'scen_cond_get_trigger_fired',
            'scen_cond_get_trigger_on', 'scen_cond_get_type', 'scen_cond_get_value', 'scen_cond_get_vs_player',
            'scen_cond_text_at', 'scen_effect_get_add', 'scen_effect_get_ai_toggle', 'scen_effect_get_ai_var',
            'scen_effect_get_amount', 'scen_effect_get_area', 'scen_effect_get_attack', 'scen_effect_get_attr_mode',
            'scen_effect_get_cal_area', 'scen_effect_get_cal_object', 'scen_effect_get_cal_use_area',
            'scen_effect_get_calamity', 'scen_effect_get_cam_area', 'scen_effect_get_cam_object',
            'scen_effect_get_category', 'scen_effect_get_civ_points', 'scen_effect_get_clear',
            'scen_effect_get_day_cycle', 'scen_effect_get_duration', 'scen_effect_get_favorites',
            'scen_effect_get_flare_area', 'scen_effect_get_float', 'scen_effect_get_hour', 'scen_effect_get_int1',
            'scen_effect_get_int2', 'scen_effect_get_kind', 'scen_effect_get_msg_players',
            'scen_effect_get_obj_stance', 'scen_effect_get_object', 'scen_effect_get_on', 'scen_effect_get_op',
            'scen_effect_get_owner_players', 'scen_effect_get_percent', 'scen_effect_get_player_attr',
            'scen_effect_get_players', 'scen_effect_get_stance', 'scen_effect_get_target',
            'scen_effect_get_target_players', 'scen_effect_get_task', 'scen_effect_get_task_area',
            'scen_effect_get_task_object', 'scen_effect_get_tech', 'scen_effect_get_tech_add',
            'scen_effect_get_text_kind', 'scen_effect_get_trigger', 'scen_effect_get_unit_attr',
            'scen_effect_get_use_area', 'scen_effect_get_value', 'scen_effect_text_at', 'scen_mgr_area',
            'scen_mgr_areas_at', 'scen_mgr_chat_at', 'scen_mgr_cond', 'scen_mgr_conds_at', 'scen_mgr_effect',
            'scen_mgr_effects_at', 'scen_mgr_get_time', 'scen_mgr_object', 'scen_mgr_objects_at', 'scen_mgr_queue_at',
            'scen_mgr_trigger', 'scen_mgr_triggers_at', 'scen_object_unit_count', 'scen_object_unit_id', 'scen_step',
            'scenario_manager', 'server_get_rate', 'server_get_rate_max', 'server_get_rate_min', 'server_get_seated',
            'server_set_rate_max', 'server_set_rate_min', 'set_diplomacy', 'setup_lobby_source_at',
            'setup_set_difficulty', 'setup_set_end_epoch', 'setup_set_flag', 'setup_set_resources', 'setup_set_speed',
            'setup_set_start_epoch', 'setup_set_unit_limit', 'setup_set_unknown_3fc', 'setup_set_variant',
            'setup_set_wonders', 'setup_slot_get_flags', 'setup_slot_set_citizens', 'setup_slot_set_flags',
            'setup_slot_set_index', 'setup_slot_set_unknown_1c', 'setup_slot_set_unknown_30',
            'setup_slot_set_unknown_4', 'sm_class_family', 'sm_class_group', 'sm_class_rps', 'sm_cond_holds',
            'sm_object_holds', 'sm_pick_player', 'spec_in_image', 'stop_msg_make', 'tech_data_get_requires',
            'text_get_extent_left', 'text_get_extent_right', 'text_set_string', 'trig_cond_get_index',
            'trig_cond_get_join', 'trig_cond_get_not', 'trig_effect_get_delay', 'trig_effect_get_index',
            'trig_effect_get_kind', 'trigger_conds_at', 'trigger_effects_at', 'ui_control_click_event',
            'ui_control_fire_select', 'ui_control_select_event', 'unit_damage', 'unit_get_contacts_count',
            'unit_mgr_train_citizens', 'wall_place', 'world_change_pop_total', 'world_get_pop_each', 'world_recount',
            'world_set_player_count', 'zone_get_drop',
        })
        # The native media owner holds the lock. The retail callback and
        # separate graphics_lock call must both disappear from the native path.
        self.assertFalse({'graphics_lock', 'patch_acquire'} & edges.keys())
        self.assertFalse(gaps['missing_calls'] or gaps['left_out_calls'])
        native_installers = {
            'patch_acquire', 'patch_effects_step', 'patch_unit_remove_effect',
            'patch_air_crash_effect', 'patch_air_crash_splash', 'patch_heli_crash_effect', 'patch_heli_crash_splash',
            'patch_aim', 'patch_allied_both', 'patch_chat_line_draw_text', 'patch_disease_draw', 'patch_error_box',
            'patch_gate_scans', 'patch_gather', 'patch_heal_work', 'patch_healable', 'patch_hurricane_draw',
            'patch_lets_pass', 'patch_limit_steps', 'patch_map_scales', 'patch_missile_aim', 'patch_order_marks_all',
            'patch_particle2d_draw', 'patch_particle3d_draw', 'patch_phys_step', 'patch_pick_listed',
            'patch_prepare_transforms', 'patch_rain_draw', 'patch_reload_wait', 'patch_resource_string',
            'patch_save_done_pop', 'patch_send_wait', 'patch_set_stance', 'patch_sim_wait', 'patch_skip_intro',
            'patch_snow_draw', 'patch_srand', 'patch_start_exec', 'patch_team_refit', 'patch_teams_build',
            'patch_train_citizens', 'patch_units_ground_pass', 'patch_units_pick_mouse', 'patch_units_pick_rect',
            'patch_victory_check', 'patch_virus_draw', 'patch_water_splash_draw',
            'patch_farm_fx_draw', 'patch_farm_fx_update',
            'patch_add_selected_execute', 'patch_camera_eye_z', 'patch_camera_lift_z', 'patch_camera_sight',
            'patch_camera_tilt', 'patch_click_unfollow', 'patch_click_unlock', 'patch_cp_delete',
            'patch_cp_is_human', 'patch_cursor_ground_z', 'patch_disable_mouse_move_execute',
            'patch_draw_list', 'patch_draw_small', 'patch_dropoff_check', 'patch_edit_box_keyboard',
            'patch_editor_camera', 'patch_editor_frame', 'patch_editor_open', 'patch_energy_wall_link',
            'patch_fill_ghosts', 'patch_frame_mouse', 'patch_frame_sleep', 'patch_free_turn',
            'patch_herd_update', 'patch_home_rotation_execute', 'patch_icon_bar_draw_text',
            'patch_icon_bar_left_up', 'patch_icon_bar_refresh', 'patch_icon_bar_right_up',
            'patch_main_multiplayer', 'patch_map_cliff_pass_elevation', 'patch_map_cliff_pass_load',
            'patch_map_cliff_pass_paint', 'patch_map_cliff_remove', 'patch_map_elevation_change',
            'patch_map_set_texture_cliff', 'patch_map_set_texture_load', 'patch_mesh_set_color_set',
            'patch_mesh_set_water_color_set', 'patch_minimap_copy_data', 'patch_minimap_queue',
            'patch_minimap_scale', 'patch_order_discard', 'patch_other_resolution', 'patch_player_color',
            'patch_quake_center', 'patch_quake_look_at', 'patch_rotate_camera_execute', 'patch_rotate_free',
            'patch_scene_release', 'patch_scroll_execute', 'patch_scroll_timer', 'patch_se_command_move',
            'patch_se_command_up', 'patch_se_elevation_delete', 'patch_se_elevation_init',
            'patch_select_unit', 'patch_select_units_execute', 'patch_sp_buttons',
            'patch_status_button_draw_text', 'patch_step_end', 'patch_toggle_selected_execute',
            'patch_ui_form_ops', 'patch_unselect_all_execute', 'patch_view_pitch',
            'patch_ambient_can_place', 'patch_fs_find', 'patch_graphics_screenshot', 'patch_lasso_send',
            'patch_load_file', 'patch_load_saved', 'patch_map_paint_colors', 'patch_map_paint_terrain',
            'patch_memfile_load', 'patch_mesh_color_table', 'patch_minimap_redraw', 'patch_parse_cmdline',
            'patch_save_write', 'patch_se_blank_map', 'patch_se_delete', 'patch_se_ghost_preview',
            'patch_se_move', 'patch_se_paint_area', 'patch_se_paint_elevation', 'patch_se_paint_mountains',
            'patch_se_paint_terrain', 'patch_se_place_gate', 'patch_se_place_unit', 'patch_se_place_wall',
            'patch_se_quick_read', 'patch_se_random_map', 'patch_se_redo', 'patch_se_rotate',
            'patch_se_terrain_delete', 'patch_se_terrain_init', 'patch_se_undo', 'patch_se_unit_delete',
            'patch_se_unit_init', 'patch_se_unit_list_add', 'patch_se_unit_update', 'patch_sel_pack',
            'patch_selection_sound', 'patch_set_music_folder', 'patch_snd_play', 'patch_snd_playref',
            'patch_snd_set_max_channels',
            'patch_diplomacy_button', 'patch_editor_form', 'patch_editor_resolution',
            'patch_grab_scroll_execute', 'patch_graph_add_point', 'patch_graph_combine', 'patch_graph_prune',
            'patch_hot_key_zoom_execute', 'patch_key_scroll_execute', 'patch_random_map_types_load',
            'patch_units_maps_clear', 'patch_units_trees_clear', 'patch_wheel_zoom_execute',
        }
        self.assertEqual(gaps['missing_calls'].keys(), control['problems']['missing_calls'].keys() - removed)
        self.assertNotIn('tile_is_space', result['stubs']['missing'])
        self.assertIn('ai/defence.c:dock_sail_tile', result['direct_calls']['tile_is_space'])
        self.assertIn('engine/mapgen.c:mg_kind', result['direct_calls']['tile_is_space'])
        self.assertEqual(gaps['left_out_calls'].keys(), control['problems']['left_out_calls'].keys() - native_installers
                         - {'patch_human_stock_add', 'patch_shore_to_unload', 'patch_unload_ctor',
                            'patch_slot_goal', 'patch_attack_alert', 'patch_goalset_read', 'patch_unit_node_free',
                            'patch_target_ok', 'patch_cp_goal_done', 'patch_tech_grant', 'patch_train_town',
                            'patch_cast_done', 'patch_repair_goal', 'patch_intel_file_hp', 'patch_damage_points',
                            'patch_kill_stat', 'patch_range_sort', 'patch_build_save', 'patch_asg_queue_pop'})
        calls = result['direct_calls']
        for name in ('player_get_next_pop_cap', 'player_set_next_pop_cap'):
            self.assertNotIn(name, result['stubs']['missing'])
            self.assertEqual(set(calls[name]), {'ai/econ.c:pop_cap_tick'})
        for name in ('goal_get_dest_z', 'goal_set_dest_z', 'goal_is_heal'):
            self.assertNotIn(name, result['stubs']['missing'])
            self.assertIn('ai/heroes.c:' + ('heroes_tick' if name == 'goal_is_heal' else 'hr_restale'), calls[name])
        for caller, functions in {
            'ai/diplo.c:diplo_screen_vassals': ('diplomacy_rows', 'diplomacy_row_civ'),
            'engine/editor_orders.c:hook_eo_up': ('editor_unit_under_mouse', 'eeseuic_command_units_get_press_at'),
            'engine/editor_orders.c:editor_orders_clear': ('editor_selection_n', 'editor_selection_unit', 'unit_halt'),
            'engine/terrain_palette.c:tp_remap': ('map_corner_row', 'corner_row_at'),
            'screens/diplomacy.c:ds_edit': ('native_diplomacy_edit',),
            'engine/camera.c:cmd_scrolltest': ('native_scroll_size', 'native_scroll_destroy'),
            'engine/sound.c:hook_set_music_folder': ('set_music_folder',),
            'engine/collect.c:uc_select_record': ('native_select_unit_record',),
            'engine/collect.c:uc_fill_tree': ('native_select_tree_record',),
            'engine/render_units.c:tl_record': ('native_tree_at',),
            'ageofai.c:building_level_ground': ('building_keeps_ground', 'mesh_set_z', 'mesh_compute_normal'),
            'engine/mapgen.c:mapgen_types_add': ('map_types_add',),
            'engine/mapgen.c:mapgen_safe_point': ('unit_board',),
            'engine/mapgen.c:mapgen_unit_facing': ('unit_set_yaw',),
            'engine/camera.c:camera_zoom_set': ('game_camera',),
            'engine/sound.c:sound_tick': ('sound_manager',),
            'engine/collect.c:uc_bars': ('native_draw_bars',),
            'engine/collect.c:uc_fill': ('native_clear_draw_bars', 'native_shadow_key', 'graphics_anim_texture'),
            'screens/diplomacy.c:ds_cut_in': ('native_ui_pane_clip',),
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
            self.assertTrue(check.check(texts, plat, gen.MOD))


if __name__ == '__main__':
    unittest.main()
