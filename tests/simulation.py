"""After generation, exercise native save and map operations against the paired engine."""
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
API = HERE.parent / 'openee64/api'
ENGINE = Path(os.environ['OPENEE64']).resolve()
GAME = ENGINE / 'src/Empire Earth'


def body(file, head):
    text = file.read_text(encoding='latin-1')
    i = text.index(head)
    return text[i:text.index('\n}', i) + 2] + '\n'


def fixture(work):
    goals = GAME / 'Units/EEUGBuildRepair.cpp'
    repair = body(goals, 'long EEUGBuildRepair::RepairPointers(')
    assert 'if (USavedID(this->mTarget) != -1)' in repair and 'else\n        this->mTarget = NULL;' in repair
    assert 'EEUGBuildRepair::Save(' not in (ENGINE / 'src/Art of Conquest/Empire Earth/Units/EEUGBuildRepair.cpp').read_text()
    (work / 'stock.inc').write_text(
        body(goals, 'long EEUGBuildRepair::Save(')
        + body(GAME / 'Units/EEComplexUnit.cpp', 'long EEComplexUnit::LoadCargo(')
        + body(ENGINE / 'src/Low-Level Engine/Graphics Engine/GETransformation.cpp',
               'void GETransformation::SetOrientationYPR(float'))
    names = ('setup_get_start_epoch', 'setup_get_variant', 'map_types_add', 'unit_board',
             'unit_set_yaw', 'transform_orient')
    missing = (API / 'gen/missing.h').read_text(encoding='latin-1')
    for name in names:
        assert f'openee64_missing("{name}"' not in missing
    source = (API / 'random_map.cpp').read_text()
    start = source.index('extern "C" int setup_get_start_epoch(')
    (work / 'native.inc').write_text(source[start:source.index('extern "C" const char *map_type_name_text(', start)])
    subprocess.run(['clang++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-I', work, '-I', ENGINE / 'include', '-I', API.parent,
                    HERE / 'simulation.cpp', '-o', work / 'test'], check=True)
    subprocess.run([work / 'test'], check=True)


with tempfile.TemporaryDirectory() as folder:
    fixture(Path(folder))
