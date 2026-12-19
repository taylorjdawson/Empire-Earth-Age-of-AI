"""Run the native diplomacy adapters and their callers on synthetic UI and network objects."""
import os
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
engine = Path(os.environ['OPENEE64'])
api = root / 'openee64/api'
ui = (api / 'ui.cpp').read_text()
messages = (api / 'messages.cpp').read_text()
screen = (root / 'dll/screens/diplomacy.c').read_text(encoding='latin1')
declarations = (api / 'gen/game_api.h').read_text()
missing = (api / 'gen/missing.h').read_text()
lle = engine / 'src/Low-Level Engine/User Interface'


def extract(text, first, end='\n}'):
    i = text.index(first)
    return text[i:text.index(end, i) + len(end)] + '\n'


code = ui[ui.index('static GERectangle controlRectangle('):ui.index('extern "C" ee_ui_control *button_new(')]
code += extract(messages, 'extern "C" void chat_type_send(') + extract(messages, 'extern "C" void chat_pick_send(')
names = re.findall(r'extern "C" [^\n(]*?\b(\w+)\(', code)
assert len(names) == 18
headers = ''
for name in names:
    assert 'openee64_missing("' + name + '"' not in missing
    headers += 'extern "C" ' + re.search(r'^.+?\b' + name + r'\([^;\n]*\);$', declarations, re.M)[0] + '\n'
form = (lle / 'UIForm.cpp').read_text(encoding='latin1')
code = headers + extract(form, 'void UIForm::SetFormUpdateEvent(') + code
code += extract(screen, 'internal void ds_send_text(') + extract(screen, 'internal void ds_pics_scale(')
with tempfile.TemporaryDirectory() as folder:
    tmp = Path(folder)
    (tmp / 'adapters.inc').write_text(code)
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', root / 'openee64', '-I', engine / 'include', '-I', tmp,
                    Path(__file__).with_suffix('.cpp'), '-o', tmp / 'test'], check=True)
    subprocess.run([tmp / 'test'], check=True)
print('PASS form groups, label, hotkey and update references, bitmap copies and queued chat restoration')
