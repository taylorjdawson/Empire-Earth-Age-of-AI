"""Real map record callbacks and selection codecs on synthetic streams and unit lists, offline."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
API = ROOT / 'openee64/api'
ENGINE = Path(os.environ['OPENEE64']).resolve()
SRC = ENGINE / 'src/Empire Earth'


def body(text, start):
    i = text.index(start)
    return text[i:text.index('\n}', i) + 2] + '\n'


def fixture(work):
    bindings = (API / 'gen/game_api.h').read_text(encoding='latin-1').splitlines()
    prefixes = ('typedef uint8_t (__thiscall *load_file_fn)', 'int patch_load_file(', 'uint8_t load_file(',
                'int fs_file_write(', 'int fs_file_read(', 'int fs_file_set_position(', 'int fs_file_get_position(',
                'int fs_file_get_length(', 'int save_write(', 'typedef void (__thiscall *mesh_color_table_fn)')
    declarations = [line for line in bindings if line.startswith(prefixes)]
    assert len(declarations) == len(prefixes)
    (work / 'declarations.inc').write_text('\n'.join(declarations) + '\n')
    palette = (ROOT / 'dll/engine/terrain_palette.c').read_text(encoding='latin-1')
    (work / 'palette.inc').write_text(
        palette[palette.index('#define TP_SLOTS'):palette.index('internal ee_se_terrain *g_tp_panel')]
        + body(palette, 'internal unsigned tp_parse(') + body(palette, 'internal unsigned tp_owned(')
        + body(palette, 'internal uint32_t tp_save('))
    (work / 'palette_load.inc').write_text(
        body(palette, 'internal void tp_apply(') + body(palette, 'internal int tp_same(')
        + body(palette, 'internal void __thiscall hook_tp_color_table(')
        + body(palette, 'internal void tp_load('))
    game = (API / 'game.cpp').read_text()
    (work / 'native.inc').write_text(
        game[game.index('extern "C" int fs_file_get_length('):game.index('extern "C" float game_cos(')]
        + game[game.index('// over: WriteSaveGame'):game.index('// End map persistence')])
    memory = (ENGINE / 'src/Low-Level Engine/File System/FSMemoryFile.cpp').read_text()
    message = (SRC / 'Communications/EEMessage.cpp').read_text()
    codec = message[message.index('// The selection on the wire:'):]
    (work / 'host.inc').write_text(
        ''.join(body(memory, 'long FSMemoryFile::' + method) for method in
                ('GetLength(', 'GetPosition(', 'Read(unsigned char*', 'Write(const unsigned char*', 'SetPosition('))
        + body(codec, 'static unsigned char CompressUnits(')
        + body(codec, 'static void DecompressUnits(')
        + body((SRC / 'Actions/EEALasso.cpp').read_text(), 'void EEALasso::Virtual4()')
        + body((SRC / 'Player/EEPlayer.cpp').read_text(), 'void EEPlayer::ExecuteLocalSelection(')
        .replace('EEPlayer::ExecuteLocalSelection', 'EEPlayer::StockLocal'))
    flags = ['-g', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-I', work,
             '-I', API.parent, '-I', ROOT / 'dll', '-I', ENGINE / 'include']
    subprocess.run(['clang', '-std=c11', *flags, '-c', HERE / 'map_persistence.c', '-o', work / 'hooks.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, HERE / 'map_persistence.cpp', work / 'hooks.o',
                    '-o', work / 'test'], check=True)
    subprocess.run([work / 'test'], check=True)


def check_target():
    sys.path[:0] = [str(ENGINE / 'tools'), str(ROOT / 'scripts/build')]
    import ee
    import openee64_check
    import xbuild
    ee.set_game('ee')
    target = xbuild.Target('macos-arm64')
    third = ENGINE / 'src/ThirdParty'
    inc = [xbuild.COMPAT, ENGINE / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
           *[ENGINE / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
    plat = xbuild.posix_module(target, target.out / 'game', API.parent, inc, ['-O1'])
    texts = {}
    for src in (API.parent / 'ageofai.c', API / 'game.cpp', API / 'gen/game.cpp'):
        texts[src.relative_to(API.parent).as_posix()] = subprocess.check_output(
            [*plat.head(src, 'exe', ()), '-g0', '-S', '-emit-llvm', '-Xclang', '-disable-llvm-passes',
             '-o', '-', src], text=True, cwd=ENGINE)
    overrides, labels, conflicts, calls, external = openee64_check.inspect_ir(texts, plat)
    assert overrides == labels and not conflicts, (overrides ^ labels, conflicts)
    for tag in ('save_write', 'load_file', 'memfile_load', 'selection_pack', 'selection_local'):
        prefix = '#define AGE_NEXT_' + tag + ' "'
        name = (API / 'gen/next.h').read_text().split(prefix)[1].split('$next"')[0]
        assert name in overrides, tag
    for name, caller in [('native_selection_install', 'select_install'), ('native_selection_test', 'cmd_seltest'),
                         ('native_map_records', 'map_file_install'), ('patch_load_file', 'map_file_install'),
                         ('load_file', 'hook_mf_load_file'), ('native_economy_aoc', 'data_order_install')]:
        assert caller in calls[name], name
    retired = {'patch_fs_find', 'patch_lasso_send', 'patch_sel_pack', 'patch_selection_sound', 'patch_save_write',
               'patch_memfile_load', 'original_volume', 'original_directory', 'fs_path_add', 'fs_path_of',
               'fs_main_path', 'fs_dir_count', 'fs_archive_count', 'sel_pack', 'select_rect', 'select_msg_init',
               'select_msg_new', 'select_msg_get_ids_begin', 'select_msg_get_ids_end'}
    assert not retired.intersection(calls), retired.intersection(calls)
    assert not external.intersection({'native_selection_install', 'native_selection_test', 'native_map_records',
                                      'load_file', 'patch_load_file'})
    print('PASS arm64 chains, ABI and direct callers for map records, data order and selection')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-target', action='store_true')
    if parser.parse_args().check_target:
        check_target()
    with tempfile.TemporaryDirectory() as folder:
        fixture(Path(folder))
