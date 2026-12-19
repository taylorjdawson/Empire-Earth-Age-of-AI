"""After native API generation, run the real adapters on synthetic, independently sized host objects."""
import os
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
api = root / 'openee64/api'
engine = Path(os.environ['OPENEE64'])
mesh = (engine / 'include/lle/GETerrainMesh.h').read_text()
sound = (root / 'dll/engine/sound.c').read_text()
missing = (api / 'gen/missing.h').read_text()


def adapters(file, first, last):
    source = (api / file).read_text()
    code = source[source.index('extern "C" ' + first):source.index('extern "C" ' + last)]
    for name in re.findall(r'extern "C" .*?\b(\w+)\(', code):
        assert f'openee64_missing("{name}"' not in missing, name
    return code


with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)
    (path / 'adapters.inc').write_text(adapters('engine_display.cpp', 'ee_camera *game_camera', 'vec3 box_get_max')
                                       + adapters('engine_sound.cpp', 'ee_sound_mgr *sound_manager', 'void sound_at'))
    (path / 'mesh.inc').write_text('\n'.join(re.search(r'[^\n]* ' + method + r'\([^{}]+\{[^}]+}', mesh).group()
                                            for method in ('GetIsValidTile', 'GetWaterInfo')))
    (path / 'sound.inc').write_text('\n'.join(re.search(r'internal int ' + method + r'\(.*?\n}', sound, re.S).group()
                                             for method in ('sound_paused_count', 'sound_mix_hooks')))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', api.parent, '-I', engine / 'include', '-I', path, Path(__file__).with_suffix('.cpp'),
                    '-o', path / 'test'], check=True)
    subprocess.run([path / 'test'], check=True)
print('PASS camera and wheel, display, terrain, sound vectors and mixer guards')
