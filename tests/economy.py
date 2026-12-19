"""After native generation, exercise the town, research and intelligence paths offline."""
import json
import os
import re
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
HERE = ROOT / 'tests'
API = ROOT / 'openee64/api'
ENGINE = Path(os.environ['OPENEE64'])
assert os.environ['OPENEE64_TARGET'] == 'macos-arm64'
GAME = ENGINE / 'build/xbuild/macos-arm64/game'
econ = (ROOT / 'dll/ai/econ.c').read_text(encoding='latin-1')
intel = (ROOT / 'dll/ai/intel.c').read_text(encoding='latin-1')
manager = (API / 'ai_managers.cpp').read_text()
tech = (API / 'gen/tech.cpp').read_text()
left_out = (API / 'gen/left_out.cpp').read_text()
missing = (API / 'gen/missing.h').read_text()
assert 'town_set_id(' not in missing and 'unit_town(' not in missing
assert 'patch_train_town(' not in left_out and 'patch_tech_grant(' not in left_out
marks = {entry['name'] for entry in json.loads((GAME / 'overridable.json').read_text())}
assert '_ZN14EETechTreeNode12ResearchNodeEv' in marks and '_ZN14EETechTreeNode12ResearchNodeEP13EEComplexUnit' in marks
assert '_ZN15EECPUnitManager15StartProductionER13EECPUMRequestRl' in marks
assert '_ZN13EEComplexUnit15FindNearestTownEv' not in marks
# A working policy fixture must never be counted as evidence of a working engine filter.
assert not any('EECPIntelligencePlayerFile6Update' in name for name in marks)
assert '_ZN26EECPIntelligencePlayerFile9CountUnitEP16EEComputerPlayerP6EEUnitb' in marks
assert 'patch_intel_file_hp(' not in left_out


def direct_calls(unit, target):
    callers = []
    with (GAME / 'obj' / ('Empire_Earth__AI_Thread__' + unit + '.cpp.entry.ll')).open() as stream:
        for line in stream:
            if line.startswith('define '):
                caller = line.split('@', 1)[1].split('(', 1)[0].strip('"')
            elif '@' + target + '(' in line and re.search(r'\b(call|invoke)\b', line):
                callers.append(caller)
    return callers


start = '_ZN15EECPUnitManager15StartProductionER13EECPUMRequestRl'
assert direct_calls('EECPUnitManager', start) == ['_ZN15EECPUnitManager6UpdateEm$base'] * 4
assert len(direct_calls('EECPCivilizationManager', start)) == 1
town = direct_calls('EECPUnitManager', '_ZN13EEComplexUnit15FindNearestTownEv')
assert town.count(start + '$base') == 1 and len(town) == 3  # UnitLost also asks twice
update = '_ZN26EECPIntelligencePlayerFile6UpdateEP16EEComputerPlayerbb'
for unit, count in [('EECPUnitSelector', 2), ('EECPCombatManager', 1), ('EECPDefenseCommander', 1)]:
    assert len(direct_calls(unit, update)) == count
with (GAME / 'obj/Empire_Earth__Tech_Tree__EETechTreeNode.cpp.entry.ll').open() as stream:
    table = next(line for line in stream if line.startswith('@_ZTV14EETechTreeNode ='))
    assert '@_ZN14EETechTreeNode12ResearchNodeEv,' in table


def section(text, start, stop='\n}'):
    i = text.index(start)
    return text[i:text.index(stop, i) + len(stop)] + '\n'


with tempfile.TemporaryDirectory() as work:
    tmp = Path(work)
    (tmp / 'policy.inc').write_text(
        section(econ, 'internal int __thiscall hook_tech_grant(')
        + section(econ, '#define TA_ZONE', 'return u && ta_takes(u) ? (ee_town *)g_ta_town : NULL;\n}')
        + section(econ, 'internal int train_at(')
        + section(intel, '#define HIF_MEM', 'internal int g_hif_mem[16][HIF_MEM];')
        + section(intel, 'internal unsigned intel_hash(', ' }')
        + section(intel, 'internal struct { unsigned known, all, walks;', '    return 1;\n}'))
    (tmp / 'native.inc').write_text(
        section(manager, '// patch_train_town selects', 'return theResult ? 1 : 0;\n}')
        + section(tech, '// EETechTreeNode::ResearchNode:', 'sNext_tech_grant(layer::obj<EETechTreeNode>(o))); }'))
    flags = ['-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-I', tmp,
             '-I', ENGINE / 'include', '-I', ROOT / 'openee64']
    subprocess.run(['clang', '-std=c11', *flags, '-c', HERE / 'economy.c', '-o', tmp / 'policy.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, HERE / 'economy.cpp', tmp / 'policy.o', '-o', tmp / 'test'], check=True)
    subprocess.run([tmp / 'test'], check=True)
print('PASS training and research chains, isolated intelligence policy')
