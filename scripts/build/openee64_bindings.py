"""Resolve OpenEE64's override names for one build. The engine tools are on sys.path."""
from collections import defaultdict
import json
import re
import subprocess


def portable_signature(text):
    # Only for matching the source declaration. Always emit the target's original spelling.
    return re.sub(r'\s*([<>,*&()])\s*', r'\1', text.replace('std::__1::', 'std::'))


class Bindings:
    def __init__(self, target, entries, demangle, exports=None):
        self.target = target
        self.names = defaultdict(list)
        seen = set()
        for entry in entries:
            name = entry['name']
            if name in seen:
                raise SystemExit(f'duplicate override: {name}')
            seen.add(name)
            if target:
                if not name.startswith('_Z') or not entry.get('signature'):
                    raise SystemExit(f'{target}: invalid Itanium override: {name}')
                if name not in exports or name + '$base' not in exports:
                    raise SystemExit(f'{target}: missing entry or base export for {name}')
            full = demangle(name)
            if not full:
                raise SystemExit(f'cannot demangle override: {name}')
            match = re.search(r'((?:[\w~<>]+::)*(?:operator\S+|[\w~]+))\(', full)
            if match:
                self.names[match[1]].append((full, name))
        if not self.names:
            raise SystemExit('no overridable functions found')

    def select(self, signature):
        qualified = signature.split('(', 1)[0]
        candidates = self.names.get(qualified, [])
        if self.target:
            candidates = [(full, name) for full, name in candidates
                          if portable_signature(full) == portable_signature(signature)]
        elif len(candidates) > 1 and signature == qualified + '()':
            # MSVC prints a nullary virtual such as ResearchNode as (void).
            # Keep the unit-taking overload and const variants out of this slot.
            empty = re.compile(re.escape(qualified) + r'\(\s*(?:void)?\s*\)\s*$')
            candidates = [(full, name) for full, name in candidates if empty.search(full)]
        if len(candidates) != 1:
            raise SystemExit(f'{self.target or "Windows"}: expected one marked {signature}, found {len(candidates)}')
        return candidates[0][1]

    def next_label(self, signature):
        name = self.select(signature)
        if self.target:
            # EE_MOD_DECORATED supplies the leading Mach-O underscore on Apple only.
            return f'EE_MOD_DECORATED("", "{name}$next")'
        return f'"{name}$next"'


def load(target, windows_build):
    if not target:
        import undname
        path = windows_build / 'exe/lib/overridable.json'
        return Bindings('', json.loads(path.read_text()), undname.undname)
    if target not in ('macos-arm64', 'macos-x86_64', 'linux-x86_64'):
        raise SystemExit(f'unsupported OPENEE64_TARGET: {target}')
    import ee
    import override_texts
    import xbuild
    ee.set_game('ee')
    platform = xbuild.Target(target)
    out = platform.out / 'game'
    exe = out / xbuild.GAME_NAMES['ee'][0]
    path = out / 'overridable.json'
    if not (path.is_file() and exe.is_file()):
        raise SystemExit(f'{target}: need {path} and {exe}')
    if platform.os == 'macos':
        arch = subprocess.check_output(['lipo', '-archs', exe], text=True).strip()
        if arch != platform.arch:
            raise SystemExit(f'{target}: unexpected executable architecture {arch}')
    return Bindings(target, json.loads(path.read_text()), override_texts.itanium_demangled,
                    xbuild.native_exported(platform, exe))
