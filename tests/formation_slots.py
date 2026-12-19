"""Exercise native placement after gen_openee64.py, with OPENEE64 set to the pinned host."""
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
ENGINE = Path(os.environ['OPENEE64']).resolve()
BASE = ENGINE / 'src/Empire Earth'
SOURCE = (ROOT / 'dll/engine/groupmove.c').read_text(encoding='latin-1')


def section(source, start, end):
    i = source.index(start)
    return source[i:source.index(end, i)]


for edition in [BASE, ENGINE / 'src/Art of Conquest/Empire Earth']:
    layout = (edition / 'Units/EEActiveGroup.cpp').read_text()
    arrange = layout.index('theFormation->Arrange(this, theSlots);')
    pair = layout.index('theSlots[theSlotOrder[k].first].mUnit', arrange)
    goal = layout.index('this->MakeSlotGoal(theUnit, theLocationGoal, theSlotLocation, theSlots[i].mHeading)', pair)
    assert arrange < pair < goal

with tempfile.TemporaryDirectory() as folder:
    d = Path(folder)
    (d / 'layout.inc').write_text(section(SOURCE, '#define FO_MAX', 'internal int fo_rank(')
                                  + section(SOURCE, 'internal void fo_sort(', 'internal void fo_unmarch('))
    (d / 'dispatch.inc').write_text(section(SOURCE, 'internal void __thiscall hook_formation_slots(',
                                             '// the ripple timer'))
    (d / 'adapter.inc').write_text((ROOT / 'openee64/api/formation.cpp').read_text().split(
        '#include "api/layer.h"')[1])
    host = (BASE / 'Units/EEActiveGroup.cpp').read_text()
    (d / 'goal.inc').write_text(section(host, 'EEUnitGoal* EEActiveGroup::MakeSlotGoal(', '#ifndef EE_AOC'))
    arrange = (BASE / 'Formations/EEFormation.cpp').read_text()
    (d / 'arrange.inc').write_text(section(arrange, 'void EEFormation::Arrange(', '\n}') + '\n}\n')
    flags = ['-O1', '-ffp-contract=off', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
             '-I', d, '-I', ROOT / 'openee64', '-I', ROOT / 'dll', '-I', ENGINE / 'include']
    subprocess.run(['clang', '-std=c11', *flags, '-c', HERE / 'formation_slots.c', '-o', d / 'layout.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, HERE / 'formation_slots.cpp', d / 'layout.o',
                    '-o', d / 'fixture'], check=True)
    subprocess.run([d / 'fixture'], check=True)
