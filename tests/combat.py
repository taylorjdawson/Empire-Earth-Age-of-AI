"""Run after gen_openee64.py against the selected macos-arm64 engine. No game data."""
from pathlib import Path
import os
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()
API = ROOT / 'openee64/api'
AI = ROOT / 'dll/ai'


def section(path, first, last):
    text = path.read_text(encoding='latin-1')
    i = text.index(first)
    return text[i:text.index(last, i)]


def function(path, first):
    return section(path, first, '\n}') + '\n}\n'


def action_cases(path):
    source = path / 'Units/EEUnitAI.cpp'
    cast = section(source, 'case kActionPostCalamityFlee:', 'case kActionIdle:')
    move = section(source, 'case kActionPrepareToMove:', 'case kActionMoveToValidMapLocation:')
    assert 'inUnit->FleeAfterCalamity(0);' in cast
    assert 'theGoal->mPathAttempts' in move and 'inUnit->StartAction(kActionIdle);' in move
    return cast + move


cases = action_cases(ENGINE / 'src/Empire Earth')
assert cases == action_cases(ENGINE / 'src/Art of Conquest/Empire Earth')
actions = (ENGINE / 'include/ee/EEUnitAction.h').read_text()
ids = re.findall(r' (kAction(?:PostCalamityFlee|PrepareToMove|Idle|HealUnit) = \d+,)', actions)
assert len(ids) == 4
with tempfile.TemporaryDirectory() as folder:
    tmp = Path(folder)
    (tmp / 'actions.inc').write_text('enum { ' + ' '.join(ids) + ' };\n')
    (tmp / 'cases.inc').write_text(cases)
    (tmp / 'combat.inc').write_text(section(API / 'unit.cpp', '// over: EEComplexUnit::FleeAfterCalamity',
                                            '// over: EEComplexUnit::GetInverseMaxVelocity'))
    (tmp / 'holy.c').write_text('''#include <stdio.h>
#define internal static
#define __thiscall
typedef struct ee_unit ee_unit;
typedef struct ee_player ee_player;
static FILE *g_log;
ee_player *unit_get_owner(const ee_unit *);
int player_get_index(const ee_player *);
ee_player *player_get_computer(const ee_player *);
int is_vanilla(ee_player *);
int GAME_AI(int);
void unit_rest(ee_unit *);
void unit_cast_done(ee_unit *, char);
int patch_cast_done(void (*hook)(ee_unit *, char));
static unsigned g_hl_cast_done[16];
''' + section(AI / 'holy.c', 'internal void __thiscall hook_cast_done(', '// an enemy player') + '''
void install_cast(void) { holy_install(); }
unsigned casts(int index) { return g_hl_cast_done[index]; }
''')
    # Probe two unmarked engine call sites separately from the installed overrides.
    math = ENGINE / 'src/Low-Level Engine/Utilities/UMath.cpp'
    earth = ENGINE / 'src/Empire Earth'
    escape = earth / 'User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp'
    graphics = earth / 'Data Pre-Loading Thread/EEGraphicObject.cpp'
    (tmp / 'lookups.inc').write_text(
        function(ENGINE / 'include/lle/LowLevelEngineCore.h', 'inline long UMFloatToLong(') +
        section(math, 'static const float kOneThird', 'static const float kMinusInfinity') +
        function(math, 'double UMArcCos(') + function(math, 'double UMArcTan2(') +
        function(escape, 'double EEGetUnitAngle(') + function(escape, 'inline bool EEUUAngleLess::operator()') +
        section(API / 'gen/unit.cpp', 'extern "C" float unit_distance(', '\n') + '\n' +
        function(graphics, 'EETagPointList* EEGraphicObject::GetTagPoints('))
    (tmp / 'sort.c').write_text("""#define internal
#define __cdecl
typedef struct ee_unit ee_unit;
float unit_distance(ee_unit *, ee_unit *);
void range_sort(void **, void **, ee_unit *);
""" + function(AI / 'attack.c', 'internal void __cdecl hook_range_sort('))
    flags = ['-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
             '-I', tmp, '-I', ENGINE / 'include', '-I', ROOT / 'openee64']
    subprocess.run(['clang', '-std=c11', *flags, '-c', tmp / 'holy.c', '-o', tmp / 'holy.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, ROOT / 'tests/combat.cpp', tmp / 'holy.o',
                    '-o', tmp / 'test'], check=True)
    subprocess.run([tmp / 'test'], check=True)
    subprocess.run(['clang', '-std=c11', *flags, '-c', tmp / 'sort.c', '-o', tmp / 'sort.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, '-I', math.parent, ROOT / 'tests/combat_lookups.cpp',
                    tmp / 'sort.o', '-o', tmp / 'lookups'], check=True)
    subprocess.run([tmp / 'lookups'], check=True)
print('Post-cast, missing goal, offline angle sort and tag lookup checks passed')
