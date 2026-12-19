#include <cassert>
#include "ee/EEModOverride.h"
#include "api/layer.h"

struct ee_player {
    int id;
    int mEnemies[2]{};
    bool out = false;
    int GetPlayerID() { return id; }
};
struct ee_unit_type { bool building = false; int attack = 0; };
struct ee_unit {
    ee_player* mPlayer;
    ee_unit_type type{};
    int mHitPoints = 10;
    bool mIsDisabled = false, protectedUnit = false;
    bool IsProtected() { return protectedUnit; }
};
using EEComplexUnit = ee_unit;
struct Search {
    ee_unit* mUnit;
    ee_player* mPlayer;
};
namespace host {
struct EEUUTargetSearch : Search { bool IsCandidate(EEComplexUnit*); };
#include "stock.inc"
}
struct EEUUTargetSearch : host::EEUUTargetSearch { bool IsCandidate(EEComplexUnit*); };
#include "bridge.inc"
static int originals, inspected;
decltype(sNext_target_ok) sNext_target_ok = [](EEUUTargetSearch* search, EEComplexUnit* target) {
    ++originals;
    return search->host::EEUUTargetSearch::IsCandidate(target);
};

#define internal static
#define __thiscall
static bool g_spoils, g_ff_on;
static int g_ff_bld_skips;
struct ff_unit { int g = 0; } member;
struct Group { bool on, attack; } g_ff[] = {{true, true}};
static ee_unit* leader;
ff_unit* ff_find(uint32_t serial, int) { return serial == 1 ? &member : nullptr; }
int unit_get_serial(ee_unit* u) { return u == leader ? 1 : 2; }
bool class_is_structure(int id) { return id == 1; }
bool player_get_out(ee_player* p) { return p->out; }
int player_get_index(ee_player* p) { return p->id; }
ee_player* unit_get_owner(ee_unit* u) { return u->mPlayer; }
ee_unit_type* unit_get_type_data(ee_unit* u) { ++inspected; return &u->type; }
int unit_type_get_class_id(ee_unit_type* t) { return t->building; }
int unit_type_get_attack(ee_unit_type* t) { return t->attack; }
static float bonus = 1;
float attack_bonus(ee_unit_type*, ee_unit_type*, int owner, int seeker) {
    assert(owner == 1 && seeker == 0);
    return bonus;
}
#include "filters.inc"

int main() {
    ee_player me{0}, enemy{1};
    me.mEnemies[1] = 1;
    ee_unit unit{&me}, other{&me}, target{&enemy};
    leader = &unit;
    EEUUTargetSearch search;
    search.mPlayer = &me;
    search.mUnit = leader;
    auto check = [&](bool expected) {
        int before = originals;
        assert(search.IsCandidate(&target) == expected);
        assert(originals == before + 1);
    };
    check(true);
    int sites = 0;
    assert(target_skip_add(sp_target_skip, &sites) == 4 && sites == 4);
    assert(target_skip_add(ff_target_skip, &sites) == 4 && sites == 4);
    assert(target_skip_add(sp_target_skip, &sites) == 4 && g_target_skip_n == 2);
    assert(!patch_target_ok(nullptr, nullptr));
    assert(!patch_target_ok([](ee_target_search*, ee_unit*) -> char { return 1; }, nullptr));
    g_ff_on = g_spoils = true;
    target.mPlayer = &me;
    check(false);
    target.mPlayer = &enemy;
    me.mEnemies[1] = 0;
    check(false);
    me.mEnemies[1] = 1;
    target.mHitPoints = 0;
    check(false);
    target.mHitPoints = 1;
    target.mIsDisabled = true;
    check(false);
    assert(!inspected);
    target.protectedUnit = true;
    check(true);
    target.mIsDisabled = false;
    target.type.building = true;
    check(false);
    assert(g_ff_bld_skips == 1);
    search.mUnit = &other;
    check(true);
    search.mUnit = leader;
    g_ff[0].attack = false;
    check(true);
    g_ff[0].attack = true;
    target.type.attack = 10;
    check(true);
    bonus = 0;
    check(false);
    bonus = 1;
    me.out = true;
    check(false);
    assert(g_ff_bld_skips == 2);
    target.type.building = false;
    check(true);
    g_spoils = g_ff_on = false;
    target.type = {true, 0};
    check(true);
}
