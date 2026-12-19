"""Exercise the native unit mission and its C caller without launching a game."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def function(file, start):
    source = (ROOT / file).read_text(encoding='latin-1')
    pos = source.index(start)
    return source[pos:source.index('\n}', pos) + 2]


bridge = function('openee64/api/attack.cpp', 'extern "C" ee_attack_group *native_launch_attack_group(')
caller = function('dll/ai/attack.c', 'internal ee_attack_group *ag_launch(')
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp) / 'attack.cpp'
    path.write_text(r"""
#include <cassert>
#include <vector>
#define EE_MOD_NATIVE
#define internal static
struct EEComputerPlayer;
struct EEPlayer { EEComputerPlayer* mComputerPlayer; };
struct EEComplexUnit {
    EEPlayer* mPlayer;
    int refs = 0;
    int GetTileX() { return 71; }
    int GetTileY() { return 19; }
};
struct EEUnit { EEComplexUnit* mComplexUnit; };
struct EETileLocation {
    int x, y;
    EETileLocation(int x=0, int y=0) : x(x), y(y) {}
};
enum { kAGTaskUnit = 7, kAGModeCombat = 2 };
struct EECPAGTask {
    struct { EETileLocation mTile; } mLocation;
    EEComplexUnit* target = nullptr;
    EEPlayer* mPlayer = nullptr;
    int mType = 0, mMode = 0;
    bool mIsActive = false;
    void SetUnit(EEComplexUnit* u) { ++u->refs; target = u; }
    ~EECPAGTask() { if (target) --target->refs; }
};
struct EECPCombatStrategy {
    int mKind = 0;
    bool reset = false, mAddFavorites = true;
    void Reset() { reset = true; }
};
struct EECPAttackGroup { std::vector<int> mSubGroups; };
static EEPlayer enemy{};
static EEComplexUnit victim{&enemy};
static int checks, launches;
static EECPAttackGroup group{{1, 2}};
struct EECPAttackCommander {
    EECPAttackGroup* result = nullptr;
    EECPAttackGroup* CreateGroupFromStrategy(EECPAGTask& t, const EECPCombatStrategy& s,
                                             std::vector<long>& ids) {
        ++launches;
        assert(t.target == &victim && s.mKind == 4 && ids == std::vector<long>{70001});
        return result;
    }
};
struct EECPCombatManager {
    EECPAttackCommander* mAttackCommander;
    bool valid = false;
    bool IsValidTask(EECPAGTask& t, EECPCombatStrategy& s, std::vector<long>& ids) {
        ++checks;
        assert(t.target == &victim && victim.refs == 1 && t.mPlayer == &enemy);
        assert(t.mLocation.mTile.x == 71 && t.mLocation.mTile.y == 19);
        assert(t.mType == 7 && t.mMode == 2 && t.mIsActive);
        assert(s.reset && s.mKind == 4 && !s.mAddFavorites);
        assert((ids == std::vector<long>{70001, 3}));
        ids.pop_back();  // The commander must see the validated list.
        return valid;
    }
};
struct EEComputerPlayer { EECPCombatManager* mCombatManager; };
using ee_unit = EEUnit;
using ee_player = EEPlayer;
using ee_attack_group = EECPAttackGroup;
namespace layer {
template<class T> T* obj(T* p) { return p; }
template<class T> T as(T p) { return p; }
}
""" + bridge + '\n' + caller + r"""
int main() {
    EECPAttackCommander cmd;
    EECPCombatManager combat{&cmd};
    EEComputerPlayer ai{&combat};
    EEPlayer pl{&ai};
    EEUnit target{&victim};
    int ids[] = {70001, 3};
    auto attempt = [&](EEPlayer* player, int* serials, int n, EEUnit* unit,
                       int valid = 0, EECPAttackGroup* expected = nullptr) {
        int ok = -1, nsg = -1;
        assert(ag_launch(player, serials, n, unit, &ok, &nsg) == expected);
        assert(ok == valid && nsg == (expected ? 2 : 0));
        assert(!victim.refs && ids[0] == 70001 && ids[1] == 3);
    };
    attempt(nullptr, ids, 2, &target);
    attempt(&enemy, ids, 2, &target);
    attempt(&pl, nullptr, 2, &target);
    attempt(&pl, ids, 0, &target);
    attempt(&pl, ids, 2, nullptr);
    target.mComplexUnit = nullptr;
    attempt(&pl, ids, 2, &target);
    target.mComplexUnit = &victim;
    victim.mPlayer = nullptr;
    attempt(&pl, ids, 2, &target);
    victim.mPlayer = &enemy;
    combat.mAttackCommander = nullptr;
    attempt(&pl, ids, 2, &target);
    combat.mAttackCommander = &cmd;
    assert(!checks && !launches);
    attempt(&pl, ids, 2, &target);
    assert(checks == 1 && !launches);
    combat.valid = true;
    attempt(&pl, ids, 2, &target, 1);
    cmd.result = &group;
    attempt(&pl, ids, 2, &target, 1, &group);
    assert(checks == 3 && launches == 2);
}
""")
    binary = path.with_suffix('')
    subprocess.run(['clang++', '-std=c++17', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    str(path), '-o', str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print('Native attack group fixture passed')
