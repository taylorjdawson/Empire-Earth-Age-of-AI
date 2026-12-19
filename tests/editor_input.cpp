#include <cassert>
#include <vector>
#include "api/layer.h"

struct EEUnit {
    unsigned long id;
    int releases = 0;
    unsigned long GetUnitID() const { assert(!releases); return id; }
    void Dereference() { ++releases; }
};
struct EEUIFScenarioEditor {
    std::vector<EEUnit*> selected;
    unsigned long GetSelectedUnitCount() { return selected.size(); }
    EEUnit* GetSelectedUnit(unsigned long i) const { return selected.at(i); }
};
struct Mouse { int mPosition; } *gMouse;
struct Picker {
    EEUnit* target = nullptr;
    int calls = 0;
    EEUnit* PickUnit(int position, long mode) {
        assert(position == 9 && mode == 0);
        ++calls;
        return target;
    }
} gUnitPicker;
struct EESEUICCommandUnits {
    struct Point {
        float GetX() const { return 6.5f; }
        float GetY() const { return -3; }
        float GetZ() const { return 17; }
    } mPosition;
};
enum { kActionIdle = 5000 };
struct EEComplexUnit;
struct EEUnitClass { void ActionChanged(EEComplexUnit*); };
struct EEComplexUnit {
    EEUnitClass* type;
    int state = 0;
    void ClearGoalQueue(unsigned long slot) { assert(!slot && state++ == 0); }
    void ClearGoals(long slot) { assert(!slot && state++ == 1); }
    void StartAction(long action) { assert(action == kActionIdle && state++ == 2); }
    EEUnitClass* GetUnitClass() { return type; }
};
void EEUnitClass::ActionChanged(EEComplexUnit* u) { assert(u->state++ == 3); }

struct Corner { int color; long padding[5]; };
struct GETerrainMesh {
    struct GETMPointRow { unsigned long mStart, mCount; Corner* mPoints; };
    GETMPointRow* mPointRows;
};
struct EEMap { unsigned long mSize; GETerrainMesh mTerrainMesh; };
#include "bindings.inc"

int main()
{
    EEUnit world{0}, last{0xfffffffe};
    EEUIFScenarioEditor editor{{&world, nullptr, &last}};
    auto* form = layer::as<ee_editor_form*>(&editor);
    assert(!editor_selection_n(nullptr) && editor_selection_n(form) == 3);
    assert(!editor_selection_unit(nullptr, 0) && !editor_selection_unit(form, -1));
    assert(!editor_selection_unit(form, 1) && !editor_selection_unit(form, 3));
    assert(layer::obj<EEUnit>(editor_selection_unit(form, 2)) == &last && !last.releases);
    editor.selected.clear();
    assert(!editor_selection_unit(form, 0));
    assert(editor_unit_under_mouse() == UINT32_MAX && !gUnitPicker.calls);
    Mouse mouse{9};
    gMouse = &mouse;
    assert(editor_unit_under_mouse() == UINT32_MAX && gUnitPicker.calls == 1);
    gUnitPicker.target = &world;
    assert(editor_unit_under_mouse() == 0 && world.releases == 1);
    gUnitPicker.target = &last;
    assert(editor_unit_under_mouse() == 0xfffffffe && last.releases == 1);
    EESEUICCommandUnits command;
    vec3 p = eeseuic_command_units_get_press_at(layer::as<eeseuic_command_units*>(&command));
    assert(p.x == 6.5f && p.y == -3 && p.z == 17);
    EEUnitClass type;
    EEComplexUnit a{&type}, b{nullptr};
    unit_halt(nullptr);
    unit_halt(layer::as<ee_unit*>(&a));
    unit_halt(layer::as<ee_unit*>(&b));
    assert(a.state == 4 && b.state == 3);

    Corner corners[2]{};
    GETerrainMesh::GETMPointRow rows[] = {{0, 0, nullptr}, {8, 2, corners}};
    EEMap m{1, {rows}};
    auto* map = layer::as<ee_map*>(&m);
    assert(!map_corner_row(nullptr, 0) && !map_corner_row(map, 2));
    assert(!corner_row_at(map_corner_row(map, 0), 0));
    auto* row = map_corner_row(map, 1);
    assert(!corner_row_at(row, 2) && !corner_row_at(nullptr, 0));
    layer::obj<Corner>(corner_row_at(row, 1))->color = 255;
    assert(corners[1].color == 255 && !corners[0].color);
    m.mTerrainMesh.mPointRows = nullptr;
    assert(!map_corner_row(map, 0));
}
