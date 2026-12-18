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
    # These two hand-written paths also fail to perform the operation on the native build.
    manual = {'ag_launch', 'patch_formation_slots'}
    problems = {
        'missing exports': {entry['name'] + suffix for entry in plat.marked for suffix in ('', '$base')
                            if entry['name'] + suffix not in plat.exported},
        'external C++': {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)},
        'unsupported C': external & {'player_stock_at', 'lstrcmpiA', 'rd_lean_end', 'Sleep', 'stock_add_gathered',
                                     'patch_gathered_resource', 'player_stock_add', 'player_get_tribute_fee'},
        'no marked definition': requested - {override_texts.demangled(n) for n in overrides},
        'unresolved $next': labels - overrides,
        'missing $next': overrides - labels,
        'ABI conflict': {f'{n}: {s}' for n, s in conflicts.items()},
        'unbound adapters': pending,
        'zero bodies called': missing & calls.keys(),
        'failed installers called': left & calls.keys(),
        'manual fallbacks called': manual & calls.keys(),
    }
    if not overrides or not labels or not calls:
        raise SystemExit('empty override, label or call inventory')
    print(f'{len(texts)} IR units, {len(overrides)} matching overrides, '
          f'{len(overrides & labels)}/{len(labels)} matching $next labels, {len(conflicts)} ABI conflicts')
    for category, names in problems.items():
        if names:
            print(f'{category} ({len(names)}): ' + ', '.join(sorted(names)))
    return not any(problems.values())
