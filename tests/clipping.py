"""Run after native generation, against the paired engine headers."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
engine = Path(os.environ['OPENEE64'])
api = root / 'openee64/api'
ui = (api / 'ui.cpp').read_text()
control = (engine / 'src/Low-Level Engine/User Interface/UIControl.cpp').read_text()
source = (root / 'dll/screens/diplomacy.c').read_text(encoding='latin-1')
generated = (api / 'gen/game_api.h').read_text()
missing = (api / 'gen/missing.h').read_text()
for retired in ['ui_control_vtable_copy', 'ui_vt_draw_polygons', 'ui_vt_draw_text']:
    assert retired + ': refused on OpenEE64' in generated
    assert retired + '(' not in generated and retired + '(' not in missing


def section(text, first, last='\n}'):
    start = text.index(first)
    return text[start:text.index(last, start) + len(last)] + '\n'


for fn, pane in [('ds_place_rows', 'ROWS'), ('ds_tl_place', 'CHAT'), ('ds_place_items', 'ITEMS'),
                 ('ds_amt_open', 'CHAT'), ('ds_amt_hide', 'CHAT')]:
    body = section(source, 'internal void ' + fn + '(' + ('int i' if fn == 'ds_amt_open' else 'void') + ') {')
    assert 'ds_cut_controls(DS_P_' + pane + ')' in body
with tempfile.TemporaryDirectory() as folder:
    tmp = Path(folder)
    constants = ''.join(section(source, '#define DS_' + key + ' ', '\n')
                        for key in ['PAD', 'UNDER', 'ROWS', 'PAL', 'OFFER', 'SEGS', 'CHAT'])
    (tmp / 'panes.inc').write_text(constants + section(source, 'enum { DS_P_ROWS', '\n')
                                   + section(source, 'enum { DS_DOT', '\n') + section(source, 'struct ds_pane {', '\n};'))
    (tmp / 'control.inc').write_text(section(control, 'void UIControl::SetPaneClip(').replace('UIControl::', ''))
    (tmp / 'clip.inc').write_text(section(ui, 'extern "C" void native_ui_pane_clip(')
                                  + ''.join(section((api / 'gen/ui.cpp').read_text(),
                                                    'extern "C" float ui_control_get_' + edge + '(', '\n')
                                            for edge in ['left', 'right', 'top', 'bottom']))
    (tmp / 'screen.inc').write_text(section(source, 'internal float ds_pane_off(', '    return cut;\n}'))
    flags = ['-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
             '-I', tmp, '-I', engine / 'include', '-I', root / 'openee64']
    subprocess.run(['clang++', *flags, Path(__file__).with_suffix('.cpp'), '-o', tmp / 'test'], check=True)
    subprocess.run([tmp / 'test'], check=True)
print('PASS diplomacy pane membership, scroll, partial rows, editor exclusion and restore')
