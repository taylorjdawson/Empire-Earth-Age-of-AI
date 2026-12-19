// A four-tile square with a missing point and underwater corners.
// The generated C leveling loop reaches these methods via the native adapters.
struct ee_unit_type { int id, size; bool land; bool mBuildsOnElevation = true; };
using EEUnitClass = ee_unit_type;
static struct {
    bool active;
    void* FindActive(const char* name) {
        assert(!strcmp(name, "unearthed.aoc"));
        return active ? this : nullptr;
    }
} gModManager;
static int g_tf_done, farmID = -1;
static ee_unit_type farm{kUnitTypeRoboticFarm, 2, true};
static ee_unit_type* type_data(int id) { assert(id == farm.id); return &farm; }
#define UT(name) farmID
#define ut_has(id) ((id) >= 0)
#define EE_MOD_NATIVE
#define log_line(...) ((void)0)
#include "slope.inc"

extern "C" int building_keeps_ground(int);
static void farm_slope()
{
    farmID = farm.id;
    type_fixes_step();
    assert(!g_tf_done && farm.mBuildsOnElevation); // classic
    gModManager.active = true;
    farmID = -1;
    type_fixes_step();
    assert(!g_tf_done); // expansion present, types unavailable
    farmID = farm.id;
    type_fixes_step();
    assert(g_tf_done && !farm.mBuildsOnElevation && !building_keeps_ground(farm.id));
    farm.mBuildsOnElevation = true;
    type_fixes_step();
    assert(farm.mBuildsOnElevation); // once per run
}
struct ee_tile { float height = 42; };
struct GETerrainMesh {
    float z[5][5]{};
    int writes = 0, normals = 0, shores = 0;
    void SetZ(unsigned long x, unsigned long y, float value) {
        assert(!normals && !shores && z[y][x] >= 0);
        z[y][x] = value;
        ++writes;
    }
    void ComputeVertexNormal(unsigned long x, unsigned long y) {
        assert(!shores && x <= 4 && y <= 4 && !std::isnan(z[y][x]));
        ++normals;
    }
    void ComputeShorelines(unsigned long x, unsigned long y) {
        assert(normals && x < 4 && y < 4);
        ++shores;
    }
};
struct ee_map { GETerrainMesh mesh; ee_tile tiles[4][4]; };
static int unit_type_get_size(ee_unit_type* t) { return t->size; }
static int unit_type_get_id(ee_unit_type* t) { return t->id; }
static bool unit_type_is_land_building(ee_unit_type* t) { return t->land; }
static int map_get_size(ee_map*) { return 4; }
static void* map_mesh_at(ee_map* m) { return &m->mesh; }
static bool map_corner(ee_map* m, int x, int y) {
    return unsigned(x) <= 4 && unsigned(y) <= 4 && !std::isnan(m->mesh.z[y][x]);
}
static float ground_corner(ee_map* m, int x, int y) { return map_corner(m, x, y) ? m->mesh.z[y][x] : NAN; }
static ee_tile* map_tile_of(ee_map* m, int x, int y) {
    return unsigned(x) < 4 && unsigned(y) < 4 ? &m->tiles[y][x] : nullptr;
}
static void tile_set_height(ee_tile* t, float value) { t->height = value; }
#include "ground.inc"

static void ground()
{
    farm_slope();
    ee_map map;
    auto& mesh = map.mesh;
    ee_unit_type building{0, 2, true};
    for (int id = 0; id <= 1024; ++id) {
        assert(building_keeps_ground(id) == retail_keeps_ground(id));
        if (!retail_keeps_ground(id)) continue;
        ee_unit_type exempt{id, 2, true};
        assert(!building_level_ground(&map, &exempt, 0, 0));
    }
    ee_unit_type small{0, 1, true}, ship{0, 2, false};
    assert(!building_level_ground(&map, &ship, 1, 1) && !building_level_ground(&map, &small, 1, 1));
    assert(!building_level_ground(&map, &building, 3, 2) && !building_level_ground(&map, &building, -1, 0));
    assert(!mesh.writes && !mesh.normals && !mesh.shores);
    for (auto& row : mesh.z) for (auto& h : row) h = 8;
    mesh.z[0][0] = NAN;
    mesh.z[2][1] = -2;
    mesh.z[1][2] = 3;
    assert(building_level_ground(&map, &building, 0, 0));
    assert(mesh.writes == 7 && mesh.normals == 15 && mesh.shores == 8);
    assert(mesh.z[2][1] == -2 && mesh.z[1][1] == 3 && mesh.z[2][3] == 8);
    assert(map.tiles[0][0].height == 42 && map.tiles[1][0].height == -2 && map.tiles[0][2].height == 3);
    assert(map.tiles[3][3].height == 42);
    puts("PASS map leveling, exclusions, boundaries, water, normals and shorelines");
}
