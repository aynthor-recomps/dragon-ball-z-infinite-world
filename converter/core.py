"""Turns a disc image into the game: for this computer (macOS or Windows) or as an .apk for Android.

Everything is made on the player's own machine, from their own disc. The kit (made by converter/make_kit.py) has the
compiler (zig), the port's sources and the libraries; nothing of the game's."""
import json, os, plistlib, re, shutil, struct, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor, as_completed
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import apk

FROZEN = getattr(sys, 'frozen', False)
WIN, MAC = os.name == 'nt', sys.platform == 'darwin'
BIN = os.path.dirname(os.path.abspath(sys.executable))
KIT = os.environ.get('IW_KIT') or os.path.join(*([BIN, '..', 'Resources'] if FROZEN and MAC else [BIN] if FROZEN else [os.path.dirname(HERE)]), 'kit')
KIT = os.path.abspath(KIT)
# the packed app is its own Python (app.py --run); on Windows, a copy of it that can print
PY = [os.path.join(BIN, 'tool.exe') if WIN else sys.executable, '--run'] if FROZEN else [sys.executable]
QUIET = {'creationflags': 0x08000000} if WIN else {}
GAME_FLAGS = ('-O2 -fno-strict-aliasing -fwrapv -ffp-contract=off -w -fno-sanitize=all -std=gnu11 '
              '-DIW_GSREF -DIW_SP_RAW -DIW_NO_PC_DEBUG -DIW_THOR').split()

class Problem(Exception):
    """something to tell the player"""

def kit(*p):
    return os.path.join(KIT, *p)
SRC = kit('src')

def home(*p):
    """where the converter keeps its work: the same folder every time, so that a second conversion is quick"""
    d = os.environ.get('IW_WORK')
    if not d:
        base = os.environ.get('LOCALAPPDATA') if WIN else os.path.expanduser('~/Library/Application Support' if MAC else '~/.cache')
        d = os.path.join(base, 'aynthor-recomps', 'converter')
    os.makedirs(d, exist_ok=True)
    return os.path.join(d, *p)

def pref(game):
    """the installed game's own folder (SDL_GetPrefPath in thor/app_sdl.c)"""
    base = os.environ['APPDATA'] if WIN else os.path.expanduser('~/Library/Application Support')
    d = os.path.join(base, 'aynthor-recomps', game)
    os.makedirs(d, exist_ok=True)
    return d

def _env():
    return dict(os.environ, IW_GEN=home(), PYTHONUTF8='1', PYTHONDONTWRITEBYTECODE='1',
                ZIG_GLOBAL_CACHE_DIR=home('zig'), ZIG_LOCAL_CACHE_DIR=home('zig'))

def _call(cmd):
    r = subprocess.run(cmd, cwd=SRC, env=_env(), stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **QUIET)
    text = r.stdout.decode('utf-8', 'replace')
    if r.returncode:
        with open(home('error.txt'), 'w', encoding='utf-8') as f:
            f.write(' '.join(cmd) + '\n\n' + text)
        m = re.search(r'Error: (.*)', text)
        raise Problem(m.group(1) if m else 'Something went wrong.\nThe details are in ' + home('error.txt'))
    return text

GAMES = {'infinite-world': 'Dragon Ball Z: Infinite World', 'budokai4': 'Dragon Ball Z: Budokai 4'}

def which(iso):
    """(id, name) of the game on a disc image"""
    try:
        g = _call(PY + [os.path.join(SRC, 'thor', 'prepare_game.py'), '--which', iso]).split()[-1]
    except Problem as e:
        raise Problem(str(e) if 'disc' in str(e) else 'This file cannot be read.')
    return g, GAMES[g]

def zig():
    return os.environ.get('IW_ZIG') or kit('zig', 'zig.exe' if WIN else 'zig')

def _compile(jobs, tick):
    """jobs: (command, object); what is already made by the same command is kept"""
    todo = []
    for cmd, obj in jobs:
        try:
            with open(obj + '.cmd') as f:
                if f.read() == '\n'.join(cmd) and os.path.getmtime(obj) >= os.path.getmtime(cmd[-3]):
                    continue
        except OSError:
            pass
        todo.append((cmd, obj))
    done = len(jobs) - len(todo)
    def one(cmd, obj):
        _call(cmd)
        with open(obj + '.cmd', 'w') as f:
            f.write('\n'.join(cmd))
    with ThreadPoolExecutor(int(os.environ.get('IW_JOBS', 0)) or max(1, os.cpu_count() or 4)) as pool:
        work = [pool.submit(one, *t) for t in todo]
        try:
            for w in as_completed(work):
                w.result()
                done += 1
                tick(done / len(jobs))
        except BaseException:
            for w in work:
                w.cancel()
            raise

def _objects(target, game):
    gen, obj = home('gen-' + game), home('obj', target + '-' + game)
    os.makedirs(obj, exist_ok=True)
    src = os.path.join(gen, 'src') if os.path.isdir(os.path.join(gen, 'src')) else SRC
    inc = [os.path.join(src, 'runtime'), os.path.join(src, 'runtime', 'gsref'), gen, os.path.join(src, 'thor'), os.path.join(SRC, 'runtime')]
    with open(os.path.join(gen, 'wrapped.txt')) as f:
        wrap = ['-D__wrap_F_%s=F_%s' % (w, w) for w in f.read().split(';')]
    files = [os.path.join(gen, f) for f in sorted(os.listdir(gen)) if f.endswith('.c')]
    if target == 'android':      # the port's own part is in the kit, made with Android's tools (make_kit.py)
        z = zig_lib()
        cc = [zig(), 'clang', '--target=aarch64-linux-android28', '-fPIC', '-mno-outline-atomics', '-nostdinc', '-isystem', os.path.join(z, 'include'),
              '-isystem', os.path.join(z, 'libc', 'include', 'aarch64-linux-musl'), '-isystem', os.path.join(z, 'libc', 'include', 'generic-musl')]
        flags = [f for f in GAME_FLAGS if f != '-fno-sanitize=all']
    else:
        cc = [zig(), 'cc', '-target', 'x86_64-windows-gnu' if target == 'win' else 'aarch64-macos.13.0']
        if target == 'win':
            cc += ['-mcpu=x86_64_v2', '-include', os.path.join(SRC, 'thor', 'win', 'compat.h')]
            inc.append(os.path.join(SRC, 'thor', 'win'))
        inc.append(kit('include'))
        flags = GAME_FLAGS
        for d in ('runtime', 'runtime/gsref', 'runtime/gpu'):
            files += [os.path.join(src, d, f) for f in sorted(os.listdir(os.path.join(src, d)))
                      if f.endswith('.c') and f not in ('gpu_none.c', 'calltrace.c')]
        files += [os.path.join(src, 'thor', f) for f in ('plat_common.c', 'panel.c', 'buttons.c', 'art.c', 'app_sdl.c')]
        if target == 'win':
            files.append(os.path.join(SRC, 'thor', 'win', 'win.c'))
    cc += flags + wrap + ['-I' + i for i in inc]
    jobs = []
    for f in files:
        o = os.path.join(obj, os.path.basename(f) + '.o')
        jobs.append((cc + ['-c', f, '-o', o], o))
    if target != 'android':
        f, o = os.path.join(SRC, 'thor', 'font.S'), os.path.join(obj, 'font.S.o')
        jobs.append((cc[:4] + ['-I' + os.path.join(SRC, 'thor'), '-c', f, '-o', o], o))
    return jobs

def zig_lib():
    return os.environ.get('IW_ZIG_LIB') or kit('zig', 'lib')

def _link(target, game, objs, out):
    rsp = out + '.rsp'          # (Windows: a command cannot be that long)
    q = lambda s: '"' + s.replace('\\', '/') + '"'
    if target == 'android':
        k = kit('android')
        args = ['-shared', '-soname=libinfinite-world.so', '-z', 'max-page-size=16384', '-z', 'now', '--build-id=none', '--no-undefined', '--eh-frame-hdr',
                '--gc-sections', '--strip-all', '-m', 'aarch64linux', '-o', out, os.path.join(k, 'lib', 'crtbegin_so.o'),
                '--whole-archive', os.path.join(k, 'lib%s.a' % game), '--no-whole-archive', *objs,
                *[os.path.join(k, 'lib', 'lib%s.so' % n) for n in 'EGL GLESv2 aaudio android log m dl c'.split()],
                os.path.join(k, 'lib', 'builtins.a'), os.path.join(k, 'lib', 'crtend_so.o')]
        head = [zig(), 'ld.lld']
    elif target == 'win':
        head = [zig(), 'cc', '-target', 'x86_64-windows-gnu', '-mcpu=x86_64_v2']
        args = ['-o', out, *objs, kit('win', 'lib', 'libSDL3.dll.a'), kit('win', 'lib', 'libEGL.lib'), kit('win', 'lib', 'libGLESv2.lib'),
                '-lwinmm', '-luser32', '-Wl,--subsystem,windows', '-s']
    else:
        head = [zig(), 'cc', '-target', 'aarch64-macos.13.0']
        args = ['-o', out, *objs, *[kit('mac', f) for f in ('libSDL3.0.dylib', 'libEGL.dylib', 'libGLESv2.dylib', 'libthormac.dylib')],
                '-Wl,-rpath,@executable_path', '-Wl,-undefined,dynamic_lookup']
    with open(rsp, 'w', encoding='utf-8') as f:
        f.write('\n'.join(q(a) for a in args))
    _call(head + ['@' + rsp])

def _disc(iso, dest):
    """the installed game's own disc image: takes no space on the same drive"""
    try:
        if os.path.samefile(iso, dest):
            return
    except OSError:
        pass
    if os.path.lexists(dest):
        os.remove(dest)
    try:
        os.link(os.path.realpath(iso), dest)
    except OSError:
        need, free = os.path.getsize(iso), shutil.disk_usage(os.path.dirname(dest)).free
        if free < need + (1 << 28):
            raise Problem('There is not enough space: %.1f GB more needed.' % ((need + (1 << 28) - free) / 1e9))
        shutil.copyfile(iso, dest + '.part')
        os.replace(dest + '.part', dest)

def convert(iso, target, out=None, tell=lambda text, part: None, folder=None):
    """target 'mac', 'win' or 'android'. out: the .apk to write. folder: put the game there, without installing it. Returns the app or the .apk."""
    iso = os.path.abspath(iso)
    tell('Reading the game', 0.0)
    game, name = which(iso)
    if shutil.disk_usage(home()).free < 1 << 30:
        raise Problem('There is not enough space: 1 GB needed.')
    tell('Translating the game', 0.02)
    with ThreadPoolExecutor(1) as one:       # minutes without a word: the bar goes on by itself
        w, t = one.submit(_call, PY + [os.path.join(SRC, 'thor', 'prepare_game.py'), iso]), 0
        while not w.done():
            tell('Translating the game', 0.02 + 0.43 * (1 - 2.0 ** (-t / 60)))
            time.sleep(0.25)
            t += 0.25
        w.result()
    jobs = _objects(target, game)
    tell('Building the game', 0.45)
    _compile(jobs, lambda p: tell('Building the game', 0.45 + 0.45 * p))
    tell('Finishing', 0.92)
    bare = home('obj', target + '-' + game, 'game.exe' if target == 'win' else 'libinfinite-world.so' if target == 'android' else 'game')
    objs = [o for _, o in jobs]
    if target == 'win':
        objs.append(_icon_resource(game, home('obj', 'win-' + game)))
    _link(target, game, objs, bare)
    if target == 'android':
        if not out:
            out = os.path.join(os.path.dirname(iso), name.replace(':', ' -') + '.apk')
        apk.make(kit('android', game + '.apk'), {'lib/arm64-v8a/libinfinite-world.so': bare}, out, apk.load_key(home('key.json')))
    elif folder:
        out = (_mac_app if target == 'mac' else _win_app)(game, name, bare, folder)
    elif target == 'mac':
        out = _mac_app(game, name, bare)
        tell('Copying the disc', 0.95)
        _disc(iso, os.path.join(pref(game), 'disc.iso'))
    else:
        out = _win_app(game, name, bare)
        tell('Copying the disc', 0.95)
        _disc(iso, os.path.join(pref(game), 'disc.iso'))
    tell('Done', 1.0)
    return out

def _mac_app(game, name, bare, folder=None):
    app = os.path.join(folder or os.path.expanduser('~/Applications'), name.replace(':', '') + '.app')
    new = home('app')
    if os.path.isdir(new):
        shutil.rmtree(new)
    m, r = os.path.join(new, 'Contents', 'MacOS'), os.path.join(new, 'Contents', 'Resources')
    os.makedirs(m)
    os.makedirs(r)
    shutil.copy(bare, os.path.join(m, game))
    for f in os.listdir(kit('mac')):
        shutil.copy(kit('mac', f), m)
    with open(kit('icons', game + '.png'), 'rb') as f:
        png = f.read()
    with open(os.path.join(r, 'icon.icns'), 'wb') as f:
        f.write(b'icns' + struct.pack('>I', len(png) + 16) + b'ic09' + struct.pack('>I', len(png) + 8) + png)
    with open(os.path.join(new, 'Contents', 'Info.plist'), 'wb') as f:
        plistlib.dump({'CFBundleName': name, 'CFBundleDisplayName': name, 'CFBundleIdentifier': 'io.github.aynthor-recomps.' + game,
                       'CFBundleExecutable': game, 'CFBundleIconFile': 'icon', 'CFBundlePackageType': 'APPL', 'CFBundleVersion': '1',
                       'CFBundleShortVersionString': '1.0', 'NSHighResolutionCapable': True, 'LSMinimumSystemVersion': '13.0',
                       'LSApplicationCategoryType': 'public.app-category.games'}, f)
    for f in sorted(os.listdir(m), key=lambda f: f == game):
        _call(['/usr/bin/codesign', '--force', '--sign', '-', os.path.join(m, f)])
    _call(['/usr/bin/codesign', '--force', '--sign', '-', new])
    os.makedirs(os.path.dirname(app), exist_ok=True)
    if os.path.isdir(app):
        shutil.rmtree(app)
    shutil.move(new, app)
    return app

def _icon_resource(game, work):
    with open(kit('icons', game + '-256.png'), 'rb') as f:
        png = f.read()
    ico, rc, res = (os.path.join(work, 'icon.' + e) for e in ('ico', 'rc', 'res'))
    with open(ico, 'wb') as f:
        f.write(struct.pack('<HHHBBBBHHII', 0, 1, 1, 0, 0, 0, 0, 1, 32, len(png), 22) + png)
    with open(rc, 'w') as f:
        f.write('1 ICON "%s"\n' % ico.replace('\\', '/'))
    _call([zig(), 'rc', '/fo', res, '--', rc] if WIN else [zig(), 'rc', '-fo', res, '--', rc])
    return res

def _win_app(game, name, bare, folder=None):
    d = folder or os.path.join(os.environ['LOCALAPPDATA'], 'Programs', name.replace(':', ''))
    os.makedirs(d, exist_ok=True)
    exe = os.path.join(d, name.replace(':', '') + '.exe')
    try:
        shutil.copy(bare, exe)
        for f in os.listdir(kit('win')):
            if f.endswith('.dll'):
                shutil.copy(kit('win', f), d)
    except PermissionError:
        raise Problem('Close the game first.')
    if folder:
        return exe
    ps = ("$w = New-Object -ComObject WScript.Shell; foreach ($p in 'Desktop','Programs') { "
          "$s = $w.CreateShortcut([IO.Path]::Combine([Environment]::GetFolderPath($p), $env:IW_NAME + '.lnk')); "
          "$s.TargetPath = $env:IW_EXE; $s.Save() }")
    subprocess.run(['powershell', '-NoProfile', '-Command', ps], env=dict(os.environ, IW_NAME=name.replace(':', ''), IW_EXE=exe), **QUIET)
    return exe
