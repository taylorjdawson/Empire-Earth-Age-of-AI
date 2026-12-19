"""Run after gen_openee64.py. Exercise hero queue repair with generated XYZ and the native goal predicates."""
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()
UNITS = ENGINE / 'src/Empire Earth/Units'
API = ROOT / 'openee64/api'


def body(path, start):
    text = path.read_text(encoding='latin-1')
    i = text.index(start)
    return text[i:text.index('\n}', i) + 2] + '\n'


def fixture():
    missing = (API / 'gen/missing.h').read_text()
    for name in ('goal_get_dest_z', 'goal_set_dest_z', 'goal_is_heal'):
        assert f'openee64_missing("{name}"' not in missing, name
    fields = (API / 'gen/goal.cpp').read_text().splitlines()
    accessors = [s for s in fields if re.match(r'extern "C" (float|void) goal_(get|set)_dest_[xyz]\(', s)]
    assert len(accessors) == 6
    # Real enum and constructors over minimal synthetic storage, no host link.
    heal = UNITS / 'EEUGHealUnit.cpp'
    assert heal.read_text().count('this->mKind = kGoalHealUnit;') == 2
    yield r"""
#include <cassert>
#include <deque>
#include <vector>
#include "api/layer.h"
#define LLE_API
class GEVector;
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
"""
    yield body(ENGINE / 'include/ee/EEUnitGoal.h', 'enum EEUnitGoalKind {') + ';'
    yield r"""
struct EEUnitGoal {
    unsigned char mKind;
    EEUnitGoal(unsigned char kind, bool) : mKind(kind) {}
};
struct EEUGLocation : EEUnitGoal {
    GE3DPoint mLocation;
    float mYaw;
    bool mShouldFace, mUseGroupMovement, mIsForcedMove, mIsAutoWaypoint;
    unsigned char mGroupPathState;
    EEUGLocation(bool, bool, bool, unsigned char);
};
struct EEUGHealUnit : EEUGLocation {
    void* mTarget;
    long mElapsedTime;
    EEUGHealUnit(bool);
};
struct EEComplexUnit {
    struct Queue { std::deque<EEUnitGoal*> mGoals; };
    std::vector<Queue> mGoalQueues{1};
    auto& GetQueueGoals(int i) { return mGoalQueues.at(i).mGoals; }
};
"""
    yield body(UNITS / 'EEUGLocation.cpp', 'EEUGLocation::EEUGLocation(bool inArg,')
    yield body(heal, 'EEUGHealUnit::EEUGHealUnit(bool inArg)')
    yield from accessors
    for name in ('goal_is_location', 'goal_is_heal'):
        yield body(API / 'goal.cpp', 'extern "C" int ' + name + '(')
    yield body(API / 'unit.cpp', 'extern "C" ee_goal *unit_order_at(')
    yield body(API / 'unit.cpp', 'extern "C" int unit_orders(')
    yield '#define internal static\nstatic unsigned g_hr_restaled;'
    yield body(ROOT / 'dll/ai/heroes.c', 'internal void hr_restale(')
    yield r"""
int main() {
    EEUGLocation front(false, false, false, 0), old(false, true, false, 5), same(false, false, false, 0);
    front.mLocation = GE3DPoint(1.25f, 3.75f, -11.5f);
    old.mLocation = GE3DPoint(2, 9, 12);
    old.mYaw = 0.75f;
    same.mLocation = GE3DPoint(1.25f, 3.75f, 22);
    EEUGHealUnit heal(false);
    heal.mLocation = GE3DPoint(4, 5, 6);
    EEUnitGoal attack(kGoalAttackUnit, false);
    EEComplexUnit hero;
    auto* u = layer::as<ee_unit*>(&hero);
    auto& queue = hero.GetQueueGoals(0);
    queue = {&front, &heal, &attack, nullptr, &same, &old};
    assert(!goal_is_heal(unit_order_at(u, 0)) && goal_is_heal(unit_order_at(u, 1)));
    assert(!goal_is_location(unit_order_at(u, 1)) && !goal_is_heal(unit_order_at(u, 2)));
    hr_restale(u);
    assert(g_hr_restaled == 1 && old.mLocation == front.mLocation);
    assert(old.mYaw == 0.75f && old.mIsForcedMove && old.mGroupPathState == 5);
    assert(same.mLocation.mZ == 22 && heal.mLocation == GE3DPoint(4, 5, 6));
    queue = {&heal, &old};
    hr_restale(u);
    assert(g_hr_restaled == 1 && old.mLocation == front.mLocation);
    queue = {&front, &old};
    goal_set_dest_z(unit_order_at(u, 1), 42.25f);
    assert(goal_get_dest_z(unit_order_at(u, 1)) == 42.25f);
    assert(old.mLocation == GE3DPoint(1.25f, 3.75f, 42.25f));
}
"""


with tempfile.TemporaryDirectory() as folder:
    exe = Path(folder) / 'hero_goals'
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', ENGINE / 'include', '-I', ROOT / 'openee64', '-x', 'c++', '-', '-o', exe],
                   text=True, input='\n'.join(fixture()), check=True)
    subprocess.run([exe], check=True)
    print('Hero goal height, queue repair and heal kind passed')
