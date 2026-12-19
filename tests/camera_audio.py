"""After native API generation, run the real adapters on synthetic, independently sized host objects."""
import argparse
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
api = root / 'openee64/api'
engine = Path(os.environ['OPENEE64']).resolve()
mesh = (engine / 'include/lle/GETerrainMesh.h').read_text()
sound = (root / 'dll/engine/sound.c').read_text()
camera = (root / 'dll/engine/camera.c').read_text()
math = (engine / 'include/lle/LowLevelEngineCore.h').read_text()
terrain = (engine / 'src/Low-Level Engine/Graphics Engine/GETerrainMesh.cpp').read_text()
missing = (api / 'gen/missing.h').read_text()


def adapters(file, first, last):
    source = (api / file).read_text()
    code = source[source.index('extern "C" ' + first):source.index('extern "C" ' + last)]
    for name in re.findall(r'extern "C" .*?\b(\w+)\(', code):
        assert f'openee64_missing("{name}"' not in missing, name
    return code


def check_target():
    sys.path[:0] = [str(engine / 'tools'), str(root / 'scripts/build')]
    import ee
    import openee64_check
    import override_texts
    import xbuild
    ee.set_game('ee')
    override_texts.use_itanium()
    assert os.environ['OPENEE64_TARGET'] == 'macos-arm64'
    target = xbuild.Target('macos-arm64')
    third = engine / 'src/ThirdParty'
    inc = [xbuild.COMPAT, engine / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
           *[engine / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
    plat = xbuild.posix_module(target, target.out / 'game', api.parent, inc, ['-O1'])
    texts = {}
    for src in (api.parent / 'ageofai.c', api / 'engine_display.cpp', api / 'engine_sound.cpp'):
        texts[src.name] = subprocess.check_output(
            [*plat.head(src, 'exe', ()), '-gline-tables-only', '-S', '-emit-llvm', '-Xclang',
             '-disable-llvm-passes', '-o', '-', src], text=True, cwd=engine)
    overrides, labels, conflicts, calls, external = openee64_check.inspect_ir(texts, plat)
    assert not conflicts, conflicts
    unresolved = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
    assert not unresolved, unresolved
    for name in ('game_camera', 'camera_yaw', 'window_set_width', 'mesh_z', 'sound_manager', 'set_music_folder',
                 'native_scroll_size', 'scroll_action_init', 'native_scroll_destroy'):
        assert name in calls and name not in external, name
    names = dict(re.findall(r'#define AGE_NEXT_(\w+) "(.+?)\$next"', (api / 'gen/next.h').read_text()))
    for tag in ('capture', 'music_folder', 'sound_limit', 'sound_play', 'sound_ref', 'mixer_set', 'mixer_play', 'mixer_volume'):
        sym = names[tag]
        assert sym in overrides & labels and {sym, sym + '$base'} <= plat.exported, tag
        assert any(e['name'] == sym and e['kind'] == 'presentation' for e in plat.marked)
    for name in ('native_camera_capture', 'native_sound_watch', 'native_sound_take', 'native_sound_clamp',
                 'native_sound_lock', 'native_sound_unlock', 'native_mixer_rate', 'native_mixer_limit',
                 'native_mixer_channels', 'native_mixer_status', 'patch_set_music_folder'):
        assert name in calls and name not in external, name
    retail = {'ee_graphics_screenshot', 'patch_graphics_screenshot', 'mix_channels', 'mix_max_channels',
              'mix_rate', 'mix_set_rate', 'mixer_fn_at', 'patch_snd_play', 'patch_snd_playref', 'patch_snd_set_max_channels'}
    assert not retail.intersection(calls), retail.intersection(calls)
    c = texts['ageofai.c']
    files = dict(re.findall(r'^!(\d+) = !DIFile\(filename: "([^"]+)"', c, re.M))
    locations = dict(re.findall(r'^!(\d+) = distinct !DISubprogram\(.*?file: !(\d+)', c, re.M))
    owners = {fn for fn, idx in re.findall(r'^define .*?@([\w.$]+)\(.*?!dbg !(\d+)', c, re.M)
              if 'engine/' in files.get(locations.get(idx, ''), '')}
    direct = {name for name, callers in calls.items() if callers & owners}
    assert 'camera_yaw' in direct and 'scroll_action_init' in direct
    gaps = set(re.findall(r'openee64_missing\("(\w+)"', missing))
    left = set(re.findall(r'extern "C" int (\w+)\(', (api / 'gen/left_out.cpp').read_text()))
    print('PASS focused lowering and C++ imports. Distinct direct engine gaps', len(direct & gaps),
          'and installers', len(direct & left))


parser = argparse.ArgumentParser()
parser.add_argument('--check-target', action='store_true')
if parser.parse_args().check_target:
    check_target()


with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)
    (path / 'adapters.inc').write_text(adapters('engine_display.cpp', 'ee_camera *game_camera', 'vec3 box_get_max')
                                       + adapters('engine_sound.cpp', 'ee_sound_mgr *sound_manager', 'void sound_at'))
    (path / 'mesh.inc').write_text('\n'.join(re.search(r'[^\n]* ' + method + r'\([^{}]+\{[^}]+}', mesh).group()
                                            for method in ('GetIsValidTile', 'GetWaterInfo')))
    (path / 'height.inc').write_text(
        re.search(r'inline long UMFloatToLong\(float .*?\n}', math, re.S).group()
        + re.search(r'inline unsigned long UMFloorUnsigned\(float .*?\n}', math, re.S).group()
        + re.search(r'double GETerrainMesh::GetMeshZ\(float .*?\n}', terrain, re.S).group())
    (path / 'command.inc').write_text(re.search(r'internal void cmd_scrolltest\(.*?\n}', camera, re.S).group())
    (path / 'sound.inc').write_text('\n'.join(re.search(r'internal int ' + method + r'\(.*?\n}', sound, re.S).group()
                                             for method in ('sound_paused_count', 'sound_mix_hooks')))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', api.parent, '-I', engine / 'include', '-I', path, Path(__file__).with_suffix('.cpp'),
                    '-o', path / 'test'], check=True)
    subprocess.run([path / 'test'], check=True)
print('PASS camera and wheel, display, terrain, sound vectors and mixer guards')
