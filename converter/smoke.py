#!/usr/bin/env python3
"""Does the kit build a program here?   smoke.py KIT mac|win|android   (with empty stand-ins for the game's code: thor/stub_game.py)"""
import os, shutil, subprocess, sys
os.environ['IW_KIT'] = os.path.abspath(sys.argv[1])
os.environ['IW_WORK'] = os.path.abspath(os.path.join('build', 'smoke'))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import core
subprocess.run([sys.executable, 'thor/stub_game.py'], check=True)
game, gen = 'infinite-world', core.home('gen-infinite-world')
shutil.copytree('gen-stub', gen, dirs_exist_ok=True)
with open(os.path.join(gen, 'wrapped.txt'), 'w') as f:
    f.write(';'.join('00' + w for w in '2383a0 203470 11def8 11dd40 27b450 13b760 1281a0'.split()))
try:
    jobs = core._objects(sys.argv[2], game)
    core._compile(jobs, lambda p: None)
    out = core.home('game.exe')
    objs = [o for _, o in jobs] + ([core._icon_resource(game, core.home())] if sys.argv[2] == 'win' else [])
    core._link(sys.argv[2], game, objs, out)
    if sys.argv[2] == 'android':
        core.apk.make(core.kit('android', game + '.apk'), {'lib/arm64-v8a/libinfinite-world.so': out}, core.home('game.apk'), core.apk.load_key(core.home('key.json')))
except core.Problem:
    with open(core.home('error.txt'), encoding='utf-8') as f:
        sys.exit(f.read()[-6000:])
print('built', os.path.getsize(out), 'bytes')
if core.WIN and sys.argv[2] == 'win':      # the installation: the program, its libraries and the shortcuts
    exe = core._win_app(game, core.GAMES[game], out)
    link = subprocess.run(['powershell', '-NoProfile', '-Command', "Test-Path ([IO.Path]::Combine([Environment]::GetFolderPath('Programs'), 'Dragon Ball Z Infinite World.lnk'))"],
                          stdout=subprocess.PIPE, text=True).stdout.strip()
    print(exe, sorted(os.listdir(os.path.dirname(exe))), 'shortcut:', link)
    if link != 'True':
        sys.exit('no shortcut')
