// Real engine angle math, stock sort and native adapter. No engine world or game data.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
#include "UMTables.h"
#include "ee/EEModOverride.h"
#include "lle/USort.h"
#include "bindings.inc"

struct EEUnit {
    long x, y;
    long GetTileX() const { return x; }
    long GetTileY() const { return y; }
};
struct EEComplexUnit : EEUnit {};
namespace stock {
struct EEUUAngleLess {
    EEComplexUnit* mUnit;
    explicit EEUUAngleLess(EEComplexUnit* unit) : mUnit(unit) {}
    bool operator()(EEUnit*, EEUnit*) const;
};
#include "angles.inc"
}

static EEComplexUnit origin{};
static size_t evaluations, delegated;
double EEGetUnitAngle(EEUnit* from, EEUnit* to)
{
    assert(from == &origin);
    ++evaluations;
    return stock::EEGetUnitAngle(from, to);
}
#include "distance.inc"
#include "adapter.inc"
extern "C" void hook_range_sort(void**, void**, ee_unit*);

static void original(EEComplexUnit* from, std::vector<EEUnit*>& attackers)
{
    assert(from == &origin);
    ++delegated;
    stock::EESortEscapeAttackers(from, attackers);
}
decltype(sNext_range_sort) sNext_range_sort = original;

static void check(std::vector<EEUnit*> attackers)
{
    auto expected = attackers;
    auto key = [](EEUnit* u) { return static_cast<float>(stock::EEGetUnitAngle(&origin, u)); };
    std::stable_sort(expected.begin(), expected.end(), [&](EEUnit* a, EEUnit* b) { return key(a) < key(b); });
    auto data = attackers.data();
    evaluations = 0;
    EESortEscapeAttackers(&origin, attackers);
    assert(attackers == expected && attackers.data() == data);
    assert(evaluations == (attackers.size() < 2 ? 0 : attackers.size()));
    assert(delegated == 1);
}

int main()
{
    // The uninstalled chain preserves the host's equal-key permutations. Use only
    // exact half-pi keys here, for which the stock comparison is well defined.
    EEUnit axis[17];
    std::vector<EEUnit*> attackers;
    for (int i = 0; i < 17; ++i) {
        axis[i] = {i % 2 ? i : -i - 1, 0};
        attackers.push_back(&axis[i]);
    }
    auto expected = attackers;
    stock::EESortEscapeAttackers(&origin, expected);
    EESortEscapeAttackers(&origin, attackers);
    assert(delegated == 1 && attackers == expected);
    assert(patch_range_sort(hook_range_sort));
    // Collinear attackers at different radii share the same tile heading.
    std::reverse(attackers.begin(), attackers.end());
    check(attackers);

    // Find a key that exposes the old asymmetric comparison. Never partition
    // that input with the original comparator.
    stock::EEUUAngleLess less(&origin);
    EEUnit bad{};
    for (int i = 1; i < 50 && !less(&bad, &bad); ++i)
        bad = {i, -2};
    assert(less(&bad, &bad));
    for (size_t n : {0, 1, 2, 16, 17, 18, 63, 1024, 1025, 4097}) {
        std::vector<EEUnit> units(n, bad);
        attackers.clear();
        for (auto& u : units)
            attackers.push_back(&u);
        std::reverse(attackers.begin(), attackers.end());
        check(attackers); // equal headings, reverse address order
        for (size_t i = 0; i < n; ++i)
            units[i] = {long(i % 19) - 9, long(i % 11) - 5};
        check(attackers);
        check(attackers); // same input, including any duplicate headings
    }
    puts("PASS native escape dispatch, angle precision, one key per unit and stable ties through 4097");
}
