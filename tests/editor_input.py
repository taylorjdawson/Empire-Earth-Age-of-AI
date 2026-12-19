"""Exercise the editor adapters against instrumented controls after generation."""
from pathlib import Path
import re
import subprocess
import tempfile

api = Path(__file__).resolve().parents[1] / 'openee64/api'
functions = {
    'ui': ['editor_selection_n', 'editor_selection_unit', 'editor_unit_under_mouse',
           'eeseuic_command_units_get_press_at'],
    'unit': ['unit_clear_goals', 'unit_drop_goals', 'unit_rest', 'unit_halt'],
    'map': ['map_corner_row', 'corner_row_at'],
}
missing = (api / 'gen/missing.h').read_text()
declarations = (api / 'gen/game_api.h').read_text()
bodies = []
for unit, names in functions.items():
    source = (api / (unit + '.cpp')).read_text()
    for name in names:
        assert f'openee64_missing("{name}"' not in missing
        match = re.search(r'^extern "C" ([^\n]*\b' + name + r'\([^\n]*\))\n\{.*?^\}', source, re.M | re.S)
        assert match and match[1] + ';' in declarations, name
        bodies.append(match[0])

with tempfile.TemporaryDirectory() as folder:
    work = Path(folder)
    (work / 'bindings.inc').write_text('\n'.join(bodies))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', api.parent, '-I', work, Path(__file__).with_suffix('.cpp'), '-o', work / 'editor'], check=True)
    subprocess.run([work / 'editor'], check=True)
print('PASS editor selection, picked references, press coordinates, halt order and terrain row bounds')
