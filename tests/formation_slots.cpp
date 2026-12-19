// Use the pinned Arrange and MakeSlotGoal bodies as the next entries in the chain.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "api/layer.h"
#include "ee/EEModOverride.h"
#define LLE_API
class GEVector;
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
struct EEComplexUnit { int id; vec3 pos; float size; };
struct EEGroup {
    std::vector<EEComplexUnit*> units;
    unsigned long GetNumUnits() { return units.size(); }
    EEComplexUnit* GetUnit(long i) { return units.at(i); }
};
struct EEFormationSlot { GE3DPoint mPosition; EEComplexUnit* mUnit; float mHeading; };
struct EEUnitGoal { virtual ~EEUnitGoal() = default; };
struct EEUGLocation : EEUnitGoal {
    GE3DPoint point;
    bool flag, mIsForcedMove, mShouldFace;
    float yaw;
    bool autoWaypoint;
    unsigned char state;
    bool GetB1C() { return flag; }
    EEUGLocation(const GE3DPoint* p, bool a, bool b, bool c, float d, bool e, unsigned char f)
        : point(*p), flag(a), mIsForcedMove(b), mShouldFace(c), yaw(d), autoWaypoint(e), state(f) {}
};
namespace host {
struct EEActiveGroup : EEGroup {
    EEUnitGoal* MakeSlotGoal(EEComplexUnit*, EEUGLocation*, const GE3DPoint&, float);
};
#include "goal.inc"
struct EEFormation {
    GE3DPoint mCenter{10, 20, 7};
    int kind = 0;
    void Arrange(EEGroup*, std::vector<EEFormationSlot>&);
    void Place(std::vector<EEComplexUnit*>& units, std::vector<EEFormationSlot>& out) {
        out.clear();
        for (auto* u : units) {
            float side = u->id == 1 ? -1 : 1;
            if (kind == FORMATION_INWARD_CIRCLE || kind == FORMATION_OUTWARD_CIRCLE)
                out.push_back({{10, 20 + side * 4, float(u->id)}, u, side * 1.25f});
            else
                out.push_back({{10 + side * 4, 20, float(u->id)}, u, 0});
        }
    }
};
#include "arrange.inc"
}
struct EEActiveGroup : host::EEActiveGroup {
    EEUnitGoal* MakeSlotGoal(EEComplexUnit*, EEUGLocation*, const GE3DPoint&, float);
};
struct EEFormation : host::EEFormation {
    void Arrange(EEGroup*, std::vector<EEFormationSlot>&);
};
#include "adapter.inc"
static int arrangements, goals;
static void arrange(EEFormation* f, EEGroup* g, std::vector<EEFormationSlot>& out) {
    ++arrangements;
    f->host::EEFormation::Arrange(g, out);
}
static EEUnitGoal* make(EEActiveGroup* g, EEComplexUnit* u, EEUGLocation* order, const GE3DPoint& p, float yaw) {
    ++goals;
    return g->host::EEActiveGroup::MakeSlotGoal(u, order, p, yaw);
}
decltype(sNext_formation_slots) sNext_formation_slots = arrange;
decltype(sNext_formation_goals) sNext_formation_goals = make;
extern "C" int formation_get_kind(const void* f) { return layer::obj<EEFormation>(f)->kind; }
extern "C" vec3 unit_get_pos(const ee_unit* u) { return layer::obj<EEComplexUnit>(u)->pos; }
extern "C" float unit_get_size(const ee_unit* u) { return layer::obj<EEComplexUnit>(u)->size; }
extern "C" int unit_get_serial(const ee_unit* u) { return layer::obj<EEComplexUnit>(u)->id; }
extern "C" void install(int);
extern "C" void track_leader();
extern "C" void check_leader(ee_goal*, float, float, uint32_t);

int main() {
    EEComplexUnit a{1, {9, 0, 0}, 1}, b{2, {11, 0, 0}, 1};
    EEActiveGroup group, other;
    group.units = {&a, &b};
    EEFormation f;
    EEUGLocation order(&f.mCenter, true, false, true, 0, true, 5);
    std::vector<EEFormationSlot> slots;
    auto goal = [&](EEActiveGroup& owner, EEFormationSlot slot, float x, float y, float heading) {
        int before = goals;
        auto* raw = owner.MakeSlotGoal(slot.mUnit, &order, slot.mPosition, slot.mHeading);
        std::unique_ptr<EEUGLocation> result(static_cast<EEUGLocation*>(raw));
        assert(goals == before + 1 && result->point.mZ == slot.mPosition.mZ);
        assert(fabsf(result->point.mX - x) < 0.0001f && fabsf(result->point.mY - y) < 0.0001f);
        assert(!memcmp(&result->yaw, &heading, sizeof heading));
        assert(result->flag && !result->mIsForcedMove && result->mShouldFace && !result->autoWaypoint && result->state == 1);
        return result;
    };
    for (int i = 0; i < 2; ++i) {
        if (i) install(0);
        f.Arrange(&group, slots);
        assert(slots[0].mPosition.mX == 6 && slots[1].mPosition.mX == 14);
        goal(group, slots[0], 6, 20, 0);
    }
    install(1);
    f.Arrange(&group, slots);
    assert(arrangements == 3 && slots.size() == 2);
    assert(slots[0].mPosition.mX == 9.3f && slots[1].mPosition.mX == 10.7f);
    std::swap(slots[0].mUnit, slots[1].mUnit);
    slots[0].mHeading = 1.25f;
    goal(other, slots[0], 9.3f, 20, 1.25f);
    track_leader();
    goal(group, slots[0], 10.7f, 20, 0);
    auto leader = goal(group, slots[1], 9.3f, 20, 0);
    check_leader(layer::as<ee_goal*>(leader.get()), 9.3f, 20, 0);
    b.size = 2;
    f.Arrange(&group, slots);
    goal(group, slots[0], 10, 20, 0);
    goal(group, slots[1], 10, 17.9f, 0);
    // Two equally sized units make a ring of radius 0.5. The right-hand
    // unit takes the northern spot. Its facing follows that spot after pairing.
    b.size = 1;
    a.pos.y = b.pos.y = 20;
    for (int kind : {FORMATION_INWARD_CIRCLE, FORMATION_OUTWARD_CIRCLE}) {
        f.kind = kind;
        f.Arrange(&group, slots);
        assert(slots[0].mHeading == -1.25f && slots[1].mHeading == 1.25f);
        std::swap(slots[0].mUnit, slots[1].mUnit);
        goal(group, slots[0], 10, 20.5f, 1.25f);
        goal(group, slots[1], 10, 19.5f, -1.25f);
        EEComplexUnit unrelated{3, {}, 1};
        goal(group, {{3, 4, 5}, &unrelated, -0.0f}, 3, 4, -0.0f);
    }
    f.kind = 8;
    f.Arrange(&group, slots);
    goal(group, slots[1], 14, 20, 0);
    f.kind = FORMATION_SHORT_LINE;
    group.units.resize(1);
    f.Arrange(&group, slots);
    goal(group, slots[0], 6, 20, 0);
    puts("Native formation placement passed");
}
