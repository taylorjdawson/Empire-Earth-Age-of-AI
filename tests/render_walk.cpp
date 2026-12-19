// Compile production C and C++ against real host lists and synthetic unit state.
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "api/layer.h"
#define LLE_API
#include "lle/GEColor.h"
#include "lle/GE2DPoint.h"
class GEVector {};
#include "lle/GE3DPoint.h"
class GETransformation {};
using UWideString = std::wstring;
#include "ee/EERenderLists.h"
EERenderLists EERenderLists::sInstance;

class GEModel {};
struct EEWheel { float mAngle; GEModel *mModel; };
class EEGraphicObject {
public:
    std::vector<EEWheel *> mTurretParts;
};
struct EEComplexUnit {
    EEGraphicObject *GetModel() { return graphic; }
    EEGraphicObject *graphic;
    float *mTurretAngles;
    unsigned long mNumOrbitals, mNumWheels;
    EEWheel **mOrbitals, **mWheels;
};
static void stock(EEComplexUnit *theComplex, EERenderUnit *outUnit) {
#include "stock.inc"
}
#define EE_MOD_NATIVE
#define internal static
struct uc_part { uint32_t turn; ee_model *model; };
struct uc_copy { uc_part *parts; uint32_t n_parts, parts_cap; };
struct uc_obj { uint32_t a_at, b_at, n_a, n_b; };
#include "parts.inc"

int main() {
    GEModel first, last;
    assert(uintptr_t(&first) > UINT32_MAX);
    EEWheel a{-2.25f, &first}, b{3.75f, &last};
    EEWheel *parts[]{&a, &b};
    EEGraphicObject source{{&b}};
    float angle = -0.125f;
    EEComplexUnit unit{&source, &angle, 2, 1, parts, parts};
    auto *u = layer::as<ee_unit *>(&unit);
    EERenderUnit expected{}, result{};
    expected.mSource = result.mSource = &source;
    stock(&unit, &expected);
    uc_copy copy{};
    uc_obj obj{};
    assert(cp_turns(&copy, &obj, u));
    assert(cp_turns(&copy, &obj, u) && obj.a_at == 3 && obj.b_at == 5);
    a = {0, nullptr};
    native_resize_parts(&result, 1, obj.n_a, obj.n_b);
    uint32_t bits;
    memcpy(&bits, &angle, sizeof bits);
    native_write_part(&result, 0, 0, bits, nullptr);
    for (unsigned i = 0; i < 3; ++i)
        native_write_part(&result, i < 2 ? 1 : 2, i % 2, cp_turn_at(&copy, obj.a_at, i),
                          copy.parts[obj.a_at + i].model);
    assert(expected.mTurretModels == result.mTurretModels && expected.mTurretAngles == result.mTurretAngles);
    assert(expected.mOrbitalModels == result.mOrbitalModels && expected.mOrbitalAngles == result.mOrbitalAngles);
    assert(expected.mWheelModels == result.mWheelModels && expected.mWheelAngles == result.mWheelAngles);
    assert(native_part_angles(&result, 1, 2) == result.mOrbitalAngles.data());
    assert(!native_part_angles(&result, 2, 2));
    native_resize_parts(&result, 0, 0, 0);
    assert(result.mTurretAngles.empty() && result.mWheelModels.empty() && result.mOrbitalAngles.empty());
    parts[1] = nullptr;
    assert(!cp_turns(&copy, &obj, u) && copy.n_parts == 6);
    copy.n_parts = UINT32_MAX;
    assert(!cp_turns(&copy, &obj, u));
    copy.n_parts = 0;
    unit.mNumOrbitals = 1UL << 33;
    assert(!cp_turns(&copy, &obj, u) && copy.n_parts == 0);
    unit.mNumOrbitals = 0;
    unit.mWheels = nullptr;
    assert(!cp_turns(&copy, &obj, u) && copy.n_parts == 0);
    free(copy.parts);
}
