# PyInstaller: the converter as an app (make_kit.py's kit is put beside it afterwards: .github/workflows/converter.yml)
import ast, glob, os, sys
need = set()      # what the port's own tools import: they are run from the kit, where PyInstaller does not look
for f in glob.glob(os.path.join(SPECPATH, '..', 'tools', '**', '*.py'), recursive=True) + [os.path.join(SPECPATH, '..', 'thor', 'prepare_game.py')]:
    with open(f, encoding='utf-8') as t:
        for n in ast.walk(ast.parse(t.read())):
            need |= {x.name for x in n.names} if isinstance(n, ast.Import) else {n.module} if isinstance(n, ast.ImportFrom) and n.module else set()
need = sorted(m for m in need if m.split('.')[0] in sys.stdlib_module_names)
a = Analysis(['app.py'], pathex=[SPECPATH], hiddenimports=need + ['runpy'])
pyz = PYZ(a.pure)
icon, opts = os.path.join(SPECPATH, 'icons', 'converter.png'), [('X utf8', None, 'OPTION')]
exe = EXE(pyz, a.scripts, opts, exclude_binaries=True, name='DBZ Converter', console=False, icon=icon, target_arch=None)
parts = [exe]
if sys.platform == 'win32':
    parts.append(EXE(pyz, a.scripts, opts, exclude_binaries=True, name='tool', console=True))
coll = COLLECT(*parts, a.binaries, a.datas, name='DBZ Converter')
if sys.platform == 'darwin':
    app = BUNDLE(coll, name='DBZ Converter.app', icon=icon, bundle_identifier='io.github.aynthor-recomps.converter',
                 info_plist={'NSHighResolutionCapable': True, 'LSMinimumSystemVersion': '13.0'})
