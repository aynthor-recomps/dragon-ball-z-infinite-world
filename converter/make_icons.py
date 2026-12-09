#!/usr/bin/env python3
"""The games' icons, our own drawing (an orange ball; one red star for Infinite World, four and a red background for Budokai 4). Needs Pillow."""
import math, os
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
def star(x, y, r):
    return [(x + (r if k % 2 == 0 else r * .42) * math.sin(k * math.pi / 5), y - (r if k % 2 == 0 else r * .42) * math.cos(k * math.pi / 5)) for k in range(10)]
GAMES = {'infinite-world': ('#24307A', [(54, 54, 17)]), 'budokai4': ('#7A0F1C', [(42, 44, 9.5), (66, 44, 9.5), (42, 66, 9.5), (66, 66, 9.5)])}
ARROW = [(48, 36), (60, 36), (60, 54), (70, 54), (54, 72), (38, 54), (48, 54)]
for game, (back, stars) in list(GAMES.items()) + [('converter', ('#1B2350', []))]:
    s = 2048 / 108
    im = Image.new('RGBA', (2048, 2048))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((8 * s, 8 * s, 100 * s, 100 * s), 21 * s, fill=back)
    d.ellipse((22 * s, 22 * s, 86 * s, 86 * s), fill='#F39A1D')
    d.ellipse((26 * s, 24 * s, 72 * s, 62 * s), fill='#F8B64A')
    for t in stars:
        d.polygon([(x * s, y * s) for x, y in star(*t)], fill='#D81E28')
    if not stars:
        d.polygon([(x * s, y * s) for x, y in ARROW], fill='#0E1430')
    for n, name in ((512, game), (256, game + '-256')):
        im.resize((n, n), Image.LANCZOS).save(os.path.join(HERE, 'icons', name + '.png'))
    if not stars:
        continue
    path = lambda p: 'M' + 'L'.join('%.2f,%.2f' % q for q in p) + 'z'
    vector = ('<!-- made by converter/make_icons.py -->\n<vector xmlns:android="http://schemas.android.com/apk/res/android" android:width="108dp" '
                'android:height="108dp" android:viewportWidth="108" android:viewportHeight="108">\n'
                '    <path android:fillColor="%s" android:pathData="M0,0h108v108h-108z" />\n'
                '    <path android:fillColor="#F39A1D" android:pathData="M54,22a32,32 0 1,0 0.01,0z" />\n' % back
                + ''.join('    <path android:fillColor="#D81E28" android:pathData="%s" />\n' % path(star(*t)) for t in stars) + '</vector>\n')
    for to in (os.path.join('android', 'res-' + game, 'drawable', 'icon.xml'), os.path.join('converter', 'android', 'res', 'drawable', 'game_' + game.replace('-', '_') + '.xml')):
        with open(os.path.join(HERE, '..', to), 'w') as f:
            f.write(vector)
