"""Exercise the actual native wall preflight with unavailable or partial CPU geometry."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = (root / 'openee64/api/engine_display.cpp').read_text()
start = src.index('extern "C" int native_wall_buffers(')
walls = (root / 'dll/engine/walls.c').read_text()
assert 'return native_wall_buffers(m);' in walls
assert walls.count('if (!src || !dst) { r = -1; break; }') == 2
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    for fn in ('native_wall_finish', 'native_wall_vertices', 'native_wall_indices'):
        assert walls.count(fn + '(') == 2
    (work / 'buffers.inc').write_text(src[start:])
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined,unsigned-integer-overflow',
                    '-fno-sanitize-recover=all', '-I', work, Path(__file__).with_suffix('.cpp'), '-o', work / 'check'],
                   check=True)
    subprocess.run([work / 'check'], check=True)
print('PASS wall CPU storage, material spans, shared ownership, rollback and alternate backends')
