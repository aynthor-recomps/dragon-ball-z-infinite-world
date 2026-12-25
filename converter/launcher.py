"""The game built and started for a launcher (recomplauncher.json), without a window and in one folder.

  app.py --prepare --game DISC.iso [--data DIR]                builds the game; says "progress 0.4 text" as it goes
  app.py --play --game DISC.iso [--data DIR] [--fullscreen]    starts the game built before, with this disc

DIR (or RECOMPLAUNCHER_DATA) keeps everything: build (the games), one folder a game (its saves and settings), logs, and
cache (the converter's work, gone when the game is built)."""
import argparse, hashlib, importlib.util, json, os, shutil, struct, subprocess, sys
import core

NOT_BUILT, NO_DISC = 64, 65      # what --play stops with (exit_codes in recomplauncher.json)

def _disc(iso):
    """(game, a hash of its executable): all that is built from the disc"""
    spec = importlib.util.spec_from_file_location('prepare_game', os.path.join(core.SRC, 'thor', 'prepare_game.py'))
    port = importlib.util.module_from_spec(spec)
    keep, sys.dont_write_bytecode = sys.dont_write_bytecode, True
    try:
        spec.loader.exec_module(port)
        boot, elf = port.executable(iso)
    except SystemExit as e:
        raise core.Problem(str(e).replace('\nError: ', ''))
    except (OSError, IndexError, struct.error):
        raise core.Problem('This file cannot be read.')
    finally:
        sys.dont_write_bytecode = keep
    return port.GAMES[boot]['id'], hashlib.sha256(elf).hexdigest()

def _kit():
    """a hash of what the game is made with: another one, and it has to be made again"""
    h = hashlib.sha256()
    for top in ('src', 'icons', 'include', 'win' if core.WIN else 'mac'):
        for d, dirs, files in os.walk(core.kit(top)):
            dirs.sort()
            for f in sorted(files):
                if not f.endswith('.pyc'):
                    p = os.path.join(d, f)
                    h.update(os.path.relpath(p, core.KIT).replace(os.sep, '/').encode())
                    with open(p, 'rb') as t:
                        h.update(t.read())
    h.update(b'%d' % os.path.getsize(core.zig()))
    return h.hexdigest()

def _read(path):
    try:
        with open(path, encoding='utf-8') as f:
            return json.load(f)
    except (OSError, ValueError):
        return None

def _write(path, what):
    with open(path + '.new', 'w', encoding='utf-8') as f:
        json.dump(what, f)
    os.replace(path + '.new', path)

def _program(data, game):
    name, folder = core.GAMES[game].replace(':', ''), os.path.join(data, 'build', game)
    return os.path.join(folder, name + '.exe') if core.WIN else os.path.join(folder, name + '.app', 'Contents', 'MacOS', game)

def _built(data, game):
    """what the game was made from (None: it is not there, or not finished)"""
    return _read(os.path.join(data, 'build', game + '.json')) if os.path.isfile(_program(data, game)) else None

class _Alone:
    """one build at a time. The system lets go of the file when the converter ends, however it ends"""
    def __init__(self, data):
        self.file = open(os.path.join(data, 'build', 'lock'), 'a+b')
        try:
            if core.WIN:
                import msvcrt
                self.file.seek(0)
                msvcrt.locking(self.file.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock(self.file, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:
            self.file.close()
            raise core.Problem('The game is being built already.')
    def __enter__(self):
        return self
    def __exit__(self, *_):
        self.file.close()

def _marks(data):
    """build/done.json is there as long as one game is built (prepare.done in recomplauncher.json)"""
    done, games = os.path.join(data, 'build', 'done.json'), [g for g in core.GAMES if _built(data, g)]
    if games:
        _write(done, games)
    elif os.path.exists(done):
        os.remove(done)

def build(iso, data, tell):
    """makes the game in DIR/build, unless it is there already. Returns its program."""
    game, disc = _disc(iso)
    folder, mark = os.path.join(data, 'build', game), os.path.join(data, 'build', game + '.json')
    os.makedirs(os.path.join(data, 'build'), exist_ok=True)
    os.makedirs(os.path.join(data, game), exist_ok=True)
    with _Alone(data):
        made = {'kit': _kit(), 'disc': disc}
        if _built(data, game) == made:
            _marks(data)
            tell('Already built', 1.0)
            return _program(data, game)
        try:
            if os.path.exists(mark):
                os.remove(mark)
            _marks(data)
            if os.path.isdir(folder):
                shutil.rmtree(folder)
        except PermissionError:
            raise core.Problem('Close the game first.')
        os.makedirs(folder)
        work, before = os.path.join(data, 'cache', 'converter'), os.environ.get('IW_WORK')
        kit = os.path.join(work, 'kit.json')
        if os.path.isdir(work) and _read(kit) != made['kit']:      # (left by a build cut short, of another version)
            shutil.rmtree(work)
        os.makedirs(work, exist_ok=True)
        _write(kit, made['kit'])
        os.environ['IW_WORK'] = work
        try:
            core.convert(iso, 'win' if core.WIN else 'mac', None, lambda text, part: part < 1 and tell(text, part), folder)
        finally:
            os.environ.pop('IW_WORK')
            if before:
                os.environ['IW_WORK'] = before
        _write(mark, made)
        _marks(data)
        shutil.rmtree(work, ignore_errors=True)
        tell('Done', 1.0)
    return _program(data, game)

def play(iso, data, full=False):
    """starts the game and waits for its end. Returns its exit code."""
    try:
        game = _disc(iso)[0]
    except core.Problem as e:
        print(e, flush=True)
        return NO_DISC
    if not _built(data, game):
        print(core.GAMES[game] + ' is not built yet.', flush=True)
        return NOT_BUILT
    home = os.path.join(data, game)
    os.makedirs(home, exist_ok=True)
    os.makedirs(os.path.join(data, 'logs'), exist_ok=True)
    cmd = [_program(data, game), '--game', os.path.abspath(iso)]
    if full or os.environ.get('RECOMPLAUNCHER_MODE') == 'bigpicture':
        cmd.append('--fullscreen')
    code = subprocess.call(cmd, cwd=home, env=dict(os.environ, IW_DATA='.', IW_LOGFILE='../logs/%s.log' % game))
    return 128 - code if code < 0 else code - (1 << 32) if code >= 1 << 31 else code      # (a signal; Windows' own codes)

def prepare(discs, data):
    said = [None]
    def tell(text, part):
        line = 'progress %.2f %s' % (part, text)
        if line != said[0]:
            said[0] = line
            print(line, flush=True)
    if not discs:
        print('The game has to be built from its disc image (.iso).', flush=True)
        return 1
    for i, iso in enumerate(discs):
        try:
            build(iso, data, lambda text, part: tell(text, (i + part) / len(discs)))
        except core.Problem as e:
            error = os.path.join(data, 'cache', 'converter', 'error.txt')
            if os.path.exists(error):
                with open(error, encoding='utf-8') as f:
                    print(f.read(), flush=True)
                os.remove(error)
            why = str(e).split('\n')[0].strip()
            if 'is not one we know' in why or 'is damaged' in why:
                print('wrong-input', _disc(iso)[0], why, flush=True)
            print(why, flush=True)
            return 1
    return 0

def main(args):
    p = argparse.ArgumentParser(prog='DBZ Converter')
    p.add_argument('--prepare', action='store_true')
    p.add_argument('--play', action='store_true')
    p.add_argument('--game', action='append', default=[])
    p.add_argument('--data', default=os.environ.get('RECOMPLAUNCHER_DATA'))
    p.add_argument('--fullscreen', action='store_true')
    a = p.parse_args(args)
    data = os.path.abspath(a.data or core.home('games'))
    if a.prepare:
        return prepare(a.game, data)
    if not a.game:
        print('--play needs --game DISC.iso', flush=True)
        return NO_DISC
    return play(a.game[0], data, a.fullscreen)
