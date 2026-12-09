# PyInstaller: the converter as an app (make_kit.py's kit is put beside it afterwards: .github/workflows/converter.yml)
import os, sys
a = Analysis(['app.py'], pathex=[SPECPATH], hiddenimports=['bisect', 'collections', 'csv', 'math', 're', 'runpy', 'struct'])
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
