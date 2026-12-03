"""Read-only scan of CONTROL Resonant's program file for platform words (ASCII and UTF-16), 2026-11-30.

Usage: python scan_today.py <exe> [<other files...>]
Prints, per word, how many times it occurs, and up to N short printable contexts.
"""
import re
import sys

WORDS = ['ps5', 'prospero', 'scarlett', 'xboxseries', 'xbox', 'gdk', 'xgameruntime', 'xuser', 'xgamesave',
         'xstore', 'gameinput', 'dualsense', 'sony', 'libsce', 'sce', 'agc', 'gnm', 'pssl', 'orbis',
         'console', 'durango', 'anaconda', 'lockhart', 'platform', 'pc_dx12', 'scarlett_', 'ps5_',
         'rt_reflection_ps5', 'xgame', 'xpackage', 'xsystem', 'xtaskqueue', 'xblive', 'psn', 'trophy',
         'activity', 'npwebapi', 'playgo', 'smartdelivery']
CONTEXT_FOR = {'ps5', 'prospero', 'scarlett', 'xboxseries', 'gdk', 'xgameruntime', 'dualsense', 'libsce', 'agc',
               'pssl', 'rt_reflection_ps5', 'xgame', 'xpackage', 'playgo', 'console', 'platform', 'trophy',
               'xuser', 'gameinput', 'psn', 'npwebapi', 'xsystem'}
MAX_CONTEXT = 8


def printable(b):
    return ''.join(chr(c) if 32 <= c < 127 else '.' for c in b)


def scan(path):
    data = open(path, 'rb').read()
    low = data.lower()
    print('== %s (%d bytes)' % (path.split('\\')[-1], len(data)))
    for w in WORDS:
        wb = w.encode('ascii')
        w16 = b''.join(bytes([c, 0]) for c in wb)
        n8 = low.count(wb)
        n16 = low.count(w16)
        if n8 == 0 and n16 == 0:
            continue
        print('%-20s ascii %5d  utf16 %4d' % (w, n8, n16))
        if w in CONTEXT_FOR:
            shown = 0
            seen = set()
            for m in re.finditer(re.escape(wb), low):
                a = max(0, m.start() - 40)
                b = min(len(data), m.end() + 60)
                text = printable(data[a:b])
                key = text.strip('.')
                if key in seen:
                    continue
                seen.add(key)
                print('     0x%08x  %s' % (m.start(), text))
                shown += 1
                if shown >= MAX_CONTEXT:
                    break


for p in sys.argv[1:]:
    scan(p)
