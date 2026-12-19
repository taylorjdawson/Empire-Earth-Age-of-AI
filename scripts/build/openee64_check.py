"""Pre-link checks for the Mac layer. Compile source to IR only, without executing a module."""
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import subprocess


def compile_ir(plat, folder, jobs):
    import native_mod
    import ee

    def emit(src):
        # Same view, flags and pre-optimization stage as native_mod.compile_units.
        # Keep C line tables for the caller audit, without full C++ debug data.
        cmd = plat.head(src, 'exe', ())
        debug = '-gline-tables-only' if src.suffix == '.c' else '-g0'
        text = subprocess.check_output([*cmd, debug, '-S', '-emit-llvm', '-Xclang', '-disable-llvm-passes',
                                        '-o', '-', src], text=True, cwd=ee.ROOT)
        return src.relative_to(folder).as_posix(), text

    with ThreadPoolExecutor(jobs) as pool:
        return dict(pool.map(emit, native_mod.native_units(folder)[1]))


def inspect_ir(texts, plat):
    import override_entry
    overrides = set(override_entry.module_scan(texts, plat.marked, plat.exported))
    signatures = defaultdict(set)
    definitions, declarations, labels = set(), set(), set()
    calls = defaultdict(set)
    for text in texts.values():
        for line in text.splitlines():
            if line.startswith('define '):
                fn = override_entry.Definition(line)
                caller = fn.name
                definitions.add(caller)
                signatures[caller].add(fn.signature())
            elif line.startswith('declare '):
                # Use the engine's return/parameter lowering for both sides of C linkage.
                proto = re.sub(r'^declare (?:!dbg !\d+ )?', 'define ', line)
                fn = override_entry.Definition(proto + ' {')
                declarations.add(fn.name)
                signatures[fn.name].add(fn.signature())
            elif line.startswith('@') and '$next' in line:
                label = re.match(r'^@"\\01_(_Z[^"]+)\$next" = external global ptr', line)
                if not label:
                    raise SystemExit('invalid Mach-O $next declaration: ' + line[:160])
                labels.add(label[1])
            elif '@' in line and ('call ' in line or 'invoke ' in line):
                match = re.search(r'\b(?:call|invoke)\b.*?@([\w.$]+)\(', line)
                if match:
                    calls[match[1]].add(caller)
    conflicts = {n: sorted(signatures[n]) for n in declarations & definitions if len(signatures[n]) != 1}
    return overrides, labels, conflicts, calls, declarations - definitions - plat.exported


def manual_fallbacks(calls, targets, demangle):
    """Check native call paths that have no generated missing-body marker."""
    failed = set()
    bridge = 'native_launch_attack_group'
    mission = {demangle(name) for name, callers in calls.items() if bridge in callers}
    if ('ag_launch' not in calls.get(bridge, ()) or
            not {'EECPAGTask::SetUnit', 'EECPCombatStrategy::Reset', 'EECPCombatManager::IsValidTask',
                 'EECPAttackCommander::CreateGroupFromStrategy'} <= mission):
        failed.add('ag_launch')
    # Both overrides must check the paired installation before using callbacks.
    guarded = {demangle(caller) for caller in calls.get('_ZL18formationInstalledv', ())}
    if (not {'EEFormation::Arrange', 'EEActiveGroup::MakeSlotGoal'} <= targets & guarded or
            any('groupmove_install' not in calls.get(name, ())
                for name in ('patch_formation_slots', 'patch_formation_goals')) or
            'fo_goal_ready' not in calls.get('fo_track_goal', ())):
        failed.add('patch_formation_slots')
    return failed


SUBGROUP_POP = '_ZN20EECPPersonnelRequest16PopSurvivingUnitEv'
PANE_SETTER = '_ZN9UIControl11SetPaneClipERK10UIPaneClip'
RETAIL_DRAW = {'ui_control_vtable_copy', 'ui_vt_draw_polygons', 'ui_vt_draw_text'}


def pane_gaps(calls, exported):
    """Trace native placement through the host setter, including amount editor changes."""
    required = {
        'ds_cut_controls': {'ds_place_rows', 'ds_place_items', 'ds_tl_place', 'ds_amt_open', 'ds_amt_hide'},
        'ds_cut_in': {'ds_cut_controls'},
        'native_ui_pane_clip': {'ds_cut_in'},
        PANE_SETTER: {'native_ui_pane_clip'},
    }
    broken = {name for name, sites in required.items() if not sites.issubset(calls.get(name, ()))}
    if PANE_SETTER not in exported:
        broken.add(PANE_SETTER)
    return broken | RETAIL_DRAW.intersection(calls)


def check(texts, plat, folder):
    import override_texts
    override_texts.use_itanium()
    overrides, labels, conflicts, calls, external = inspect_ir(texts, plat)
    tables = Path(__file__).resolve().parent / 'openee64'
    generated = folder / 'api/gen'
    requested = {line.split('\t')[1] for line in (tables / 'marks.tsv').read_text().splitlines()
                 if line and not line.startswith('#')}
    pending = {line.split('\t')[0] for line in (tables / 'dropped.tsv').read_text().splitlines()
               if '\tunbound:' in line}
    missing = set(re.findall(r'openee64_missing\("(\w+)"', (generated / 'missing.h').read_text()))
    left = set(re.findall(r'extern "C" int (\w+)\(', (generated / 'left_out.cpp').read_text()))
    targets = {override_texts.demangled(n) for n in overrides}
    problems = {
        'missing exports': {entry['name'] + suffix for entry in plat.marked for suffix in ('', '$base')
                            if entry['name'] + suffix not in plat.exported},
        'external C++': {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)},
        'unsupported C': external & {'player_stock_at', 'lstrcmpiA', 'rd_lean_end', 'Sleep', 'stock_add_gathered',
                                     'patch_gathered_resource', 'player_stock_add', 'player_get_tribute_fee',
                                     'patch_formation_goals', 'native_launch_attack_group', 'patch_idle_unload',
                                     'patch_ferry_gatherers', 'patch_carrier_idle', 'native_training_town',
                                     'native_economy_aoc', 'native_discard_repair_goal', 'native_ui_pane_clip',
                                     'native_diplomacy_edit', 'native_scroll_size', 'native_scroll_destroy',
                                     'native_draw_bars', 'native_clear_draw_bars', 'native_shadow_key',
                                     'native_select_unit_record', 'native_select_tree_record', 'native_tree_at',
                                     'native_tree_list', 'native_tree_delete'},
        'no marked definition': requested - targets,
        'unresolved $next': labels - overrides,
        'missing $next': overrides - labels,
        'ABI conflict': {f'{n}: {s}' for n, s in conflicts.items()},
        'unbound adapters': pending,
        'missing native subgroup lifetime guard': {SUBGROUP_POP} - set(plat.exported),
        'retail subgroup calls': {'game_asg_queue_pop', 'patch_asg_queue_pop'} & calls.keys(),
        'incomplete pane clipping': pane_gaps(calls, plat.exported),
        'zero bodies called': missing & calls.keys(),
        'failed installers called': left & calls.keys(),
        'missing native paths': manual_fallbacks(calls, targets, override_texts.demangled),
    }
    if not overrides or not labels or not calls:
        raise SystemExit('empty override, label or call inventory')
    print(f'{len(texts)} IR units, {len(overrides)} matching overrides, '
          f'{len(overrides & labels)}/{len(labels)} matching $next labels, {len(conflicts)} ABI conflicts')
    for category, names in problems.items():
        if names:
            print(f'{category} ({len(names)}): ' + ', '.join(sorted(names)))
    return not any(problems.values())
