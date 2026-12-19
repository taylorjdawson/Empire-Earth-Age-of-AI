"""After native generation, run python -IB tests/transport.py with OPENEE64 set."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()


def section(path, start, stop):
    text = path.read_text(encoding='latin-1')
    i = text.index(start)
    return text[i:text.index(stop, i)]


with tempfile.TemporaryDirectory() as folder:
    work = Path(folder)
    landing = ROOT / 'dll/ai/landing.c'
    (work / 'filters.inc').write_text(section(landing, 'internal int ld_transport_slot(', '#ifndef EE_MOD_NATIVE'))
    (work / 'adapters.inc').write_text(section(ROOT / 'openee64/api/unit.cpp', '// over: EECPPersonnel::UnloadTransport',
                                              '// over: EECPResourceManager::TransportIdle'))
    (work / 'ferry.inc').write_text(section(ENGINE / 'src/Empire Earth/AI Thread/EECPResourceManager.cpp',
                                           'bool EECPResourceManager::FerryGatherers(', '// The container tile'))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', work, '-I', ENGINE / 'include', '-I', ROOT / 'openee64',
                    ROOT / 'tests/transport.cpp', '-o', work / 'fixture'], check=True)
    subprocess.run([work / 'fixture'], check=True)
