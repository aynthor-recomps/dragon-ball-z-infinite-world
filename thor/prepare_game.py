#!/usr/bin/env python3
"""Make the game's code from your own disc:  thor/prepare_game.py DISC.iso

1. takes the executable (SLUS_218.42) out of the disc image;
2. recompiles it to C (gen-usa) with the port's own tools;
3. copies it to gen-thor, renaming the game functions the port replaces (CMakeLists.txt)."""
import os, re, shutil, struct, subprocess, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
BOOT = 'SLUS_218.42'
WRAPPED = '002383a0 00203470 0011def8 0011dd40 0027b450 0013b760 001281a0'.split()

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
            if name.upper() == BOOT:
                f.seek(struct.unpack_from('<I', d, i + 2)[0] * 2048)
                return f.read(struct.unpack_from('<I', d, i + 10)[0])
            i += n
    other = [n for n in names if re.match(r'S[CL][A-Z]{2}_\d{3}\.\d\d$', n.upper())]
    stop('only the USA release works (SLUS-21842). ' + ('This disc is ' + other[0] if other else 'This is another disc.'))

def run(*cmd, **env):
    print('>', ' '.join(os.path.relpath(c, ROOT) if os.path.isabs(c) and c.startswith(ROOT) else c for c in cmd), flush=True)
    if subprocess.run(cmd, cwd=ROOT, env=dict(os.environ, **env)).returncode:
        stop('the step above failed')

def write_if_changed(path, text):
    if os.path.exists(path) and open(path).read() == text:
        return
    open(path, 'w').write(text)

def main():
    if len(sys.argv) != 2 or not os.path.isfile(sys.argv[1]):
        stop('usage: thor/prepare_game.py DISC.iso')
    elf = executable(sys.argv[1])
    if elf[:4] != b'\x7fELF':
        stop(BOOT + ' on this disc is damaged')
    out = os.path.join(ROOT, BOOT)
    gen, thor = os.path.join(ROOT, 'gen-usa'), os.path.join(ROOT, 'gen-thor')
    done = os.path.join(thor, '.done')
    if os.path.exists(done) and os.path.exists(out) and open(out, 'rb').read() == elf:
        print('The game\'s code is ready.')
        return
    with open(out, 'wb') as f:
        f.write(elf)
    py = sys.executable
    run('bash', 'tools/regen.sh')
    run(py, 'tools/vu/vurecomp.py', BOOT, 'gen-usa/vu1_rec.c')
    run(py, 'tools/vu/vunative.py', BOOT, 'gen-usa/vu1_native.c', VUSPLIT='4')
    run(py, 'tools/vu/vuwords.py', BOOT, 'gen-usa/vu1_words.c')
    os.makedirs(thor, exist_ok=True)
    found, files = set(), [f for f in os.listdir(gen) if f.endswith(('.c', '.h'))]
    pat = re.compile(r'^(void )F_(%s)(\(CPU \*restrict c, uint8_t \*restrict m\)\s*\{)' % '|'.join(WRAPPED), re.M)
    def real(m):
        found.add(m.group(2))
        return m.group(1) + '__real_F_' + m.group(2) + m.group(3)
    for f in files:
        text = open(os.path.join(gen, f)).read()
        write_if_changed(os.path.join(thor, f), pat.sub(real, text) if f.startswith('code_') else text)
    for f in os.listdir(thor):
        if f.endswith(('.c', '.h')) and f not in files:
            os.remove(os.path.join(thor, f))
    missing = set(WRAPPED) - found
    if missing:
        stop('game functions not found in the recompiled code: ' + ', '.join(sorted(missing)))
    open(done, 'w').close()
    print('The game\'s code is ready.')

main()
