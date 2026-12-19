"""Run with OPENEE64 set. Exercise the map and dock predicates on a synthetic one-tile map."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()


def extract(path, start, end):
    text = path.read_text(encoding='latin-1')
    first = text.index(start)
    return text[first:text.index(end, first) + len(end)]


with tempfile.TemporaryDirectory() as folder:
    work = Path(folder)
    terrain = extract(ENGINE / 'include/ee/EEMap.h', 'enum EETerrainType {', '\n};')
    tests = '\n'.join(extract(ROOT / 'openee64/api/map.cpp', f'extern "C" int tile_is_{name}(', '\n}')
                      for name in ('cliff', 'deep', 'shallows', 'space'))
    dock = extract(ROOT / 'dll/ai/defence.c', 'internal int dock_sail_tile(', '\n}')
    kind = extract(ROOT / 'dll/engine/mapgen.c', 'enum { MG_K_OFF,', '\n}')
    source = work / 'map.cpp'
    source.write_text(terrain + r"""
#include <cassert>
#include <cstddef>
#define internal static
struct EETile { long mTerrainType; };
using ee_tile = EETile;
namespace layer { template<class T> const T *obj(const ee_tile *t) { return t; } }
struct ee_map { ee_tile *tile; };
struct mg { ee_map *map; int n; int *kind; };
ee_tile *map_tile_of(ee_map *m, int, int) { return m->tile; }
ee_tile *mg_tile(const mg *g, int, int) { return g->map->tile; }
// Empty tiles have no units or structures on them.
struct ee_unit {};
struct ee_unit_type {};
void *tile_get_objects(ee_tile *) { return nullptr; }
void *tilenode_get_next(void *) { return nullptr; }
ee_unit *tilenode_get_object(void *) { return nullptr; }
ee_unit_type *unit_get_type_data(ee_unit *) { return nullptr; }
bool unit_moves(ee_unit *) { return false; }
int unit_type_get_class_id(ee_unit_type *) { return 0; }
bool class_is_structure(int) { return false; }
""" + tests + '\n' + dock + '\n' + kind + r"""
int main() {
    ee_map map = {nullptr};
    mg grid = {&map, 1, nullptr};
    assert(!dock_sail_tile(&map, 1, 0, 0, 1));
    assert(mg_kind(&grid, 0, 0) == MG_K_OFF);
    // spec/game/map.cs for the game values, independent of the engine enum.
    for (int i = 0; i <= 255; ++i) {
        ee_tile tile = {i};
        map.tile = &tile;
        assert(tile_is_space(&tile) == (i == 12));
        assert(dock_sail_tile(&map, 1, 0, 0, 1) == (i == 12));
        assert(dock_sail_tile(&map, 1, 0, 0, 0) == (i == 1 || i == 10));
        int expected = i == 12 ? MG_K_OFF : i == 9 ? MG_K_CLIFF :
                       i == 1 ? MG_K_DEEP : i == 10 ? MG_K_SHALLOWS : MG_K_LAND;
        assert(mg_kind(&grid, 0, 0) == expected);
    }
}
""")
    binary = work / 'terrain'
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', source, '-o', binary], check=True)
    subprocess.run([binary], check=True)
    print('PASS 256 terrain codes and absent tile for normal docks, space docks and map generation')
