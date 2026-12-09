#!/usr/bin/env python3
"""Make a game's code from your own disc:  thor/prepare_game.py DISC.iso      (--which DISC.iso: only says which game it is)

1. finds which game the disc is, by its executable: Infinite World (USA) or Budokai 4, a mod of the European one;
2. recompiles the executable to C (gen-GAME/rec) with the port's own tools;
3. copies it to gen-GAME, renaming the game functions the port replaces (CMakeLists.txt), and the port's own sources to
   gen-GAME/src when the game keeps its things at other addresses (config/GAME.map)."""
import os, re, struct, subprocess, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
GAMES = {   # by the executable's name; text: where its code ends
    'SLUS_218.42': {'id': 'infinite-world', 'name': 'Dragon Ball Z: Infinite World', 'text': '382000'},
    'SLES_444.44': {'id': 'budokai4', 'name': 'Dragon Ball Z: Budokai 4', 'text': '3826f0', 'mod': True},
}
WRAPPED = '2383a0 203470 11def8 11dd40 27b450 13b760 1281a0'.split()

def stop(msg):
    sys.exit('\nError: ' + msg)

def executable(iso):
    with open(iso, 'rb') as f:
        f.seek(16 * 2048)
        pvd = f.read(2048)
        if pvd[:6] != b'\x01CD001':
            stop('this is not a disc image (.iso) we can read: ' + iso)
        lba, size = struct.unpack_from('<I', pvd, 158)[0], struct.unpack_from('<I', pvd, 166)[0]
        f.seek(lba * 2048)
        d, i, names = f.read(size), 0, []
        while i < len(d):
            n = d[i]
            if n == 0:                      # the rest of the sector is empty
                i = (i // 2048 + 1) * 2048
                continue
            name = d[i + 33:i + 33 + d[i + 32]].decode('latin1').split(';')[0].rstrip('.')
            names.append(name)
            if name.upper() in GAMES:
                f.seek(struct.unpack_from('<I', d, i + 2)[0] * 2048)
                return name.upper(), f.read(struct.unpack_from('<I', d, i + 10)[0])
            i += n
    other = [n for n in names if re.match(r'S[CL][A-Z]{2}_\d{3}\.\d\d$', n.upper())]
    stop('this disc is neither Infinite World (USA, SLUS-21842) nor Budokai 4' + (': ' + other[0] if other else '.'))

def run(*cmd, **env):
    print('>', ' '.join(os.path.relpath(c, ROOT) if os.path.isabs(c) and c.startswith(ROOT) else c for c in cmd), flush=True)
    if subprocess.run(cmd, cwd=ROOT, env=dict(os.environ, **env)).returncode:
        stop('the step above failed')

def write_if_changed(path, text):
    if os.path.exists(path) and open(path, encoding='utf-8').read() == text:
        return
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)

def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()

class Map:
    """where a game keeps what the sources name by the USA game's addresses"""
    def __init__(self, path):
        self.at, self.gp = {}, {}
        for line in read(path).splitlines() if os.path.exists(path) else ():
            f = line.split('#')[0].split()
            if len(f) == 3:
                self.gp[int(f[1], 16)] = int(f[2], 16)
            elif f:
                self.at[int(f[0], 16)] = int(f[1], 16)
    def num(self, h):
        v = int(h, 16)
        return '%06x' % self.at.get(v, v)
    def source(self, t):
        t = re.sub(r'\b0x([0-9a-fA-F]{6})(?=[uU]?\b)', lambda m: '0x' + self.num(m.group(1)) if int(m.group(1), 16) in self.at else m.group(0), t)
        t = re.sub(r'F_00([0-9a-f]{6})\b', lambda m: 'F_00' + self.num(m.group(1)), t)
        return re.sub(r'GPA\(0x([0-9a-f]{4})u\)', lambda m: 'GPA(0x%xu)' % self.gp.get(int(m.group(1), 16), int(m.group(1), 16)), t)
    def hle(self, t):
        return re.sub(r'^((?:site )?)00([0-9a-f]{6}) ', lambda m: m.group(1) + '00' + self.num(m.group(2)) + ' ', t, flags=re.M)

def main():
    which = sys.argv[1:2] == ['--which']
    if len(sys.argv) != 2 + which or not os.path.isfile(sys.argv[-1]):
        stop('usage: thor/prepare_game.py [--which] DISC.iso')
    boot, elf = executable(sys.argv[-1])
    game = GAMES[boot]
    if which:
        print(game['id'])
        return
    if elf[:4] != b'\x7fELF':
        stop(boot + ' on this disc is damaged')
    print('This disc is ' + game['name'] + '.', flush=True)
    gen = os.path.join(ROOT, 'gen-' + game['id'])
    rec, src = os.path.join(gen, 'rec'), os.path.join(gen, 'src')
    os.makedirs(rec, exist_ok=True)
    amap = Map(os.path.join(ROOT, 'config', game['id'] + '.map'))
    if amap.at:                             # the port's sources, at this game's addresses
        for d in ('runtime', 'runtime/gpu', 'runtime/gsref', 'thor'):
            os.makedirs(os.path.join(src, d), exist_ok=True)
            for f in os.listdir(os.path.join(ROOT, d)):
                if f.endswith(('.c', '.h', '.m', '.inc')):
                    write_if_changed(os.path.join(src, d, f), amap.source(read(os.path.join(ROOT, d, f))))
    wrapped = [amap.num(w) for w in WRAPPED]
    write_if_changed(os.path.join(gen, 'wrapped.txt'), ';'.join('00' + w for w in wrapped))
    out, done = os.path.join(gen, boot), os.path.join(gen, '.done')
    if os.path.exists(done) and os.path.exists(out) and open(out, 'rb').read() == elf:
        print('The game\'s code is ready.')
        return
    if os.path.exists(done):
        os.remove(done)
    with open(out, 'wb') as f:
        f.write(elf)
    py = sys.executable
    funcs, entries, hle = 'iw_funcs_usa.csv', 'config/entries_usa.txt', os.path.join(gen, 'hle.txt')
    write_if_changed(hle, amap.hle(read(os.path.join(ROOT, 'config', 'hle.txt'))))
    text_hi = game['text']
    if game.get('mod'):
        funcs, entries = os.path.join(gen, 'funcs.csv'), os.path.join(gen, 'entries.txt')
        run(py, 'tools/port/mod.py', out, 'iw_funcs_full.csv', game['text'], funcs)
        found = subprocess.run([py, 'tools/port/fnptrs.py', out, funcs, game['text']], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
        if found.returncode:
            stop('the game\'s functions could not be found')
        write_if_changed(entries, read(os.path.join(ROOT, 'config', 'entries.txt')) + found.stdout)
        text_hi = '%x' % max(int(l.split(',')[2], 16) for l in read(funcs).splitlines()[1:])
    run(py, 'tools/iwrecomp/emit.py', out, funcs, rec, '--hle', hle, '--files', '96', '--entries', entries, '--boot', boot,
        '--text-end', text_hi, '--merge-tails', '--cs-elide', '--sp-names')
    run(py, 'tools/vu/vurecomp.py', out, os.path.join(rec, 'vu1_rec.c'))
    run(py, 'tools/vu/vunative.py', out, os.path.join(rec, 'vu1_native.c'), VUSPLIT='4')
    run(py, 'tools/vu/vuwords.py', out, os.path.join(rec, 'vu1_words.c'))
    found, files = set(), [f for f in os.listdir(rec) if f.endswith(('.c', '.h'))]
    pat = re.compile(r'^(void )F_00(%s)(\(CPU \*restrict c, uint8_t \*restrict m\)\s*\{)' % '|'.join(wrapped), re.M)
    def real(m):
        found.add(m.group(2))
        return m.group(1) + '__real_F_00' + m.group(2) + m.group(3)
    for f in files:
        text = read(os.path.join(rec, f))
        write_if_changed(os.path.join(gen, f), pat.sub(real, text) if f.startswith('code_') else text)
    for f in os.listdir(gen):
        if f.endswith(('.c', '.h')) and f not in files:
            os.remove(os.path.join(gen, f))
    missing = set(wrapped) - found
    if missing:
        stop('game functions not found in the recompiled code: ' + ', '.join(sorted(missing)))
    open(done, 'w').close()
    print('The game\'s code is ready.')

main()
