"""Run after generation with OPENEE64 set to the paired engine."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()


def section(path, start, stop):
    text = path.read_text(encoding='latin-1')
    i = text.index(start)
    return text[i:text.index(stop, i)]


with tempfile.TemporaryDirectory() as folder:
    work = Path(folder)
    (work / 'done.inc').write_text(section(ENGINE / 'src/Empire Earth/AI Thread/EEComputerPlayer.cpp',
                                          'void EEComputerPlayer::UnitGoalDone(', '// FUNCTION: EXE 0x43f142'))
    for label, prefix in [('base', 'src'), ('aoc', 'src/Art of Conquest')]:
        ai = ENGINE / prefix / 'Empire Earth/Units/EEUnitAI.cpp'
        idle = section(ai, 'case kActionIdle: {', 'case kActionResourcesRotting:')
        assert idle.count('inUnit->mPlayer->UnitGoalDone(inUnit);') == 1
        (work / f'{label}.inc').write_text(idle[idle.index('inUnit->DropPath();'):idle.index('break;')])
    (work / 'native.inc').write_text(section(ROOT / 'openee64/api/unit.cpp',
                                             '// over: EEUnitClass::ActionChanged', '// over: EEComplexUnit::GetInverseMaxVelocity'))
    (work / 'policy.inc').write_text(section(ROOT / 'dll/ai/carriers.c', 'internal int ca_keep_held(', 'internal int ca_plane('))
    (work / 'retail.inc').write_text(section(ROOT / 'dll/ai/carriers.c', 'internal void __thiscall hook_cp_goal_done(', '#endif'))
    (work / 'kind.inc').write_text(section(ROOT / 'dll/ai/navy.c', 'enum { NV_NONE,', '// FOOD FROM FISH'))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', work, '-I', ENGINE / 'include', '-I', ROOT / 'openee64',
                    ROOT / 'tests/carriers.cpp', '-o', work / 'fixture'], check=True)
    subprocess.run([work / 'fixture'], check=True)
