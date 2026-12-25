#!/usr/bin/env python3
"""Makes the converter's kit: what it needs to make a game out of a disc (see core.py). Run by .github/workflows/converter.yml.

  make_kit.py KIT src                                 the port's sources, the icons
  make_kit.py KIT include SDL_INCLUDE ANGLE_INCLUDE   headers: the folders with SDL3/ and EGL/
  make_kit.py KIT zig ZIG_DIR                         the compiler
  make_kit.py KIT mac SDL3.dylib ANGLE_LIB_DIR        (on a Mac)
  make_kit.py KIT win SDL_MINGW_DIR ANGLE_DLL_DIR     (after include)
  make_kit.py KIT android                             the port's own part for Android (ANDROID_HOME with the NDK, JAVA_HOME)"""
import glob, os, re, shutil, subprocess, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
GAMES = ['infinite-world', 'budokai4']

def run(*cmd, **env):
    subprocess.run([str(c) for c in cmd], cwd=ROOT, env=dict(os.environ, **env), check=True)

def copy(src, dst):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy(src, dst)

def src(kit):
    files = subprocess.run(['git', 'ls-files', 'runtime', 'thor', 'tools', 'config', '*.csv', 'LICENSE', 'THIRD_PARTY.md', 'converter/core.py'], cwd=ROOT,
                           stdout=subprocess.PIPE, text=True, check=True).stdout.splitlines()
    for f in files:
        if f.startswith('tools/replace/') or '/' in f and f.endswith('.png'):
            continue
        copy(os.path.join(ROOT, f), os.path.join(kit, 'src', f))
    for g in GAMES:
        for f in (g + '.png', g + '-256.png'):
            copy(os.path.join(ROOT, 'converter', 'icons', f), os.path.join(kit, 'icons', f))

def include(kit, sdl, angle):
    shutil.copytree(os.path.join(sdl, 'SDL3'), os.path.join(kit, 'include', 'SDL3'), dirs_exist_ok=True)
    for d in ('EGL', 'GLES2', 'GLES3', 'KHR'):
        if os.path.isdir(os.path.join(angle, d)):
            shutil.copytree(os.path.join(angle, d), os.path.join(kit, 'include', d), dirs_exist_ok=True)
    for f in glob.glob(os.path.join(angle, '*.h')):
        copy(f, os.path.join(kit, 'include', os.path.basename(f)))

def zig(kit, d):
    """without what only Zig and C++ programs need"""
    out = os.path.join(kit, 'zig')
    skip = {'libcxx', 'libcxxabi', 'libunwind', 'libtsan', 'docs', 'glibc', 'wasi', 'freebsd', 'netbsd', 'openbsd'}
    def ignore(path, names):
        rel = os.path.relpath(path, d).replace(os.sep, '/')
        if rel in ('lib', 'lib/libc'):
            return [n for n in names if n in skip]
        if rel == 'lib/libc/include':
            keep = ('any-darwin', 'any-windows', 'aarch64-linux-musl', 'generic-musl', 'aarch64-darwin', 'x86_64-windows', 'any-linux', 'aarch64-linux-any', 'x86-windows')
            return [n for n in names if not n.startswith(keep)]
        return []
    for n in ('zig', 'zig.exe'):
        if os.path.exists(os.path.join(d, n)):
            copy(os.path.join(d, n), os.path.join(out, n))
    copy(os.path.join(d, 'LICENSE'), os.path.join(out, 'LICENSE'))
    shutil.copytree(os.path.join(d, 'lib'), os.path.join(out, 'lib'), ignore=ignore, dirs_exist_ok=True)

def mac(kit, sdl, angle):
    out = os.path.join(kit, 'mac')
    os.makedirs(out, exist_ok=True)
    run('clang', '-arch', 'arm64', '-mmacosx-version-min=13.0', '-O2', '-fobjc-arc', '-dynamiclib', '-install_name', '@rpath/libthormac.dylib',
        '-o', os.path.join(out, 'libthormac.dylib'), 'thor/macos.m', '-framework', 'QuartzCore', '-framework', 'AppKit')
    for f, name in ((sdl, 'libSDL3.0.dylib'), (os.path.join(angle, 'libEGL.dylib'), None), (os.path.join(angle, 'libGLESv2.dylib'), None)):
        to = os.path.join(out, name or os.path.basename(f))
        if os.path.exists(to):
            os.remove(to)
        shutil.copy(os.path.realpath(f), to)
        os.chmod(to, 0o755)
        if 'arm64 x86_64' in subprocess.run(['lipo', '-archs', to], stdout=subprocess.PIPE, text=True).stdout.replace('x86_64 arm64', 'arm64 x86_64'):
            run('lipo', to, '-thin', 'arm64', '-output', to)
        run('install_name_tool', '-id', '@rpath/' + os.path.basename(to), to)
        run('codesign', '-fs', '-', to)

def win(kit, sdl, angle):
    out, lib = os.path.join(kit, 'win'), os.path.join(kit, 'win', 'lib')
    copy(os.path.join(sdl, 'bin', 'SDL3.dll'), os.path.join(out, 'SDL3.dll'))
    copy(os.path.join(sdl, 'lib', 'libSDL3.dll.a'), os.path.join(lib, 'libSDL3.dll.a'))
    for f in ('libEGL.dll', 'libGLESv2.dll', 'd3dcompiler_47.dll'):
        copy(os.path.join(angle, f), os.path.join(out, f))
    for name, heads in (('libEGL', ['EGL/egl.h']), ('libGLESv2', ['GLES2/gl2.h', 'GLES2/gl2ext.h'])):
        fn = set()
        for h in heads:
            with open(os.path.join(kit, 'include', h), encoding='utf-8') as f:
                fn |= set(re.findall(r'(?:EGLAPIENTRY|GL_APIENTRY) ((?:egl|gl)\w+) ?\(', f.read()))
        d = os.path.join(lib, name + '.def')
        with open(d, 'w') as f:
            f.write('LIBRARY %s.dll\nEXPORTS\n' % name + ''.join('  %s\n' % x for x in sorted(fn)))
        z = [x for x in (os.path.join(kit, 'zig', 'zig'), os.path.join(kit, 'zig', 'zig.exe')) if os.path.exists(x)][0]
        run(z, 'dlltool', '-m', 'i386:x86-64', '-d', d, '-l', os.path.join(lib, name + '.lib'))

def android(kit):
    out, sdk = os.path.join(kit, 'android'), os.environ['ANDROID_HOME']
    ndk = sorted(glob.glob(os.path.join(sdk, 'ndk', '*')))[-1]
    tool = glob.glob(os.path.join(ndk, 'toolchains', 'llvm', 'prebuilt', '*'))[0]
    run(sys.executable, 'thor/prepare_game.py', '--kit')
    for g in GAMES:
        b = os.path.join(ROOT, 'build', 'kit-' + g)
        run('cmake', '-S', ROOT, '-B', b, '-G', 'Ninja', '-DKIT=ON', '-DGEN=gen-' + g, '-DCMAKE_BUILD_TYPE=None', '-DANDROID_ABI=arm64-v8a',
            '-DANDROID_PLATFORM=android-28', '-DCMAKE_TOOLCHAIN_FILE=' + os.path.join(ndk, 'build', 'cmake', 'android.toolchain.cmake'))
        run('ninja', '-C', b)
        copy(os.path.join(b, 'libinfinite-world.a'), os.path.join(out, 'lib%s.a' % g))
        run(os.path.join(tool, 'bin', 'llvm-strip'), '--strip-debug', os.path.join(out, 'lib%s.a' % g))
        run('bash', 'android/base-apk.sh', g, os.path.join(out, g + '.apk'))
    arch = os.path.join(tool, 'sysroot', 'usr', 'lib', 'aarch64-linux-android', '28')
    for f in ['crtbegin_so.o', 'crtend_so.o'] + ['lib%s.so' % n for n in 'EGL GLESv2 aaudio android log m dl c'.split()]:
        copy(os.path.join(arch, f), os.path.join(out, 'lib', f))
    copy(glob.glob(os.path.join(tool, 'lib', 'clang', '*', 'lib', 'linux', 'libclang_rt.builtins-aarch64-android.a'))[0], os.path.join(out, 'lib', 'builtins.a'))

if __name__ == '__main__':
    kit = os.path.abspath(sys.argv[1])
    os.makedirs(kit, exist_ok=True)
    globals()[sys.argv[2]](kit, *[os.path.abspath(a) for a in sys.argv[3:]])
