#!/usr/bin/env python3
"""The converter's window: choose the disc image, Convert, and where to play.

Without a window:  app.py convert DISC.iso mac|win|android [OUT.apk]"""
import os, sys

if len(sys.argv) > 2 and sys.argv[1] == '--run':      # the packed app, as the Python that runs the port's tools
    import runpy
    sys.argv = sys.argv[2:]
    sys.path.insert(0, os.path.dirname(os.path.abspath(sys.argv[0])))
    runpy.run_path(sys.argv[0], run_name='__main__')
    sys.exit(0)

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import queue, subprocess, threading
import core

if len(sys.argv) > 3 and sys.argv[1] == 'convert':
    try:
        print('done', core.convert(sys.argv[2], sys.argv[3], sys.argv[4] if len(sys.argv) > 4 else None,
                                   lambda text, part: print('%.3f %s' % (part, text), flush=True)), flush=True)
    except core.Problem as e:
        print('problem', str(e).replace('\n', ' '), flush=True)
        sys.exit(1)
    sys.exit(0)

import tkinter as tk
from tkinter import filedialog
BACK, CARD, TEXT, DIM, ORANGE, HOT = '#0E1430', '#1B2350', '#FFFFFF', '#9AA3CF', '#F39A1D', '#FFB347'
FONT = 'Segoe UI' if core.WIN else 'Helvetica Neue'
W = 560

class Button(tk.Label):
    """a Label, as a Mac's real buttons have no colour"""
    def __init__(self, parent, text, go, main=True):
        self.colours = (ORANGE, HOT, '#1A1200') if main else (CARD, '#28326B', TEXT)
        super().__init__(parent, text=text, bg=self.colours[0], fg=self.colours[2], font=(FONT, 16, 'bold'), padx=24, pady=12, cursor='hand2', takefocus=1)
        self.bind('<Enter>', lambda e: self.config(bg=self.colours[1]))
        self.bind('<Leave>', lambda e: self.config(bg=self.colours[0]))
        self.bind('<ButtonRelease-1>', lambda e: go())
        self.bind('<Return>', lambda e: go())
        self.bind('<space>', lambda e: go())

class App:
    def __init__(self):
        self.w = tk.Tk()
        self.w.title('Dragon Ball Z Converter')
        self.w.configure(bg=BACK)
        self.w.resizable(False, False)
        self.w.geometry('%dx400+%d+%d' % (W, (self.w.winfo_screenwidth() - W) // 2, (self.w.winfo_screenheight() - 400) // 3))
        self.w.protocol('WM_DELETE_WINDOW', lambda: os._exit(0))
        self.page = None
        self.mail = queue.Queue()
        self.w.after(50, self.listen)
        self.start()
        if len(sys.argv) == 2 and sys.argv[1].lower().endswith('.iso'):      # (an .iso dropped on the app, on Windows)
            self.read(sys.argv[1])

    # ---- pages
    def new(self, title, text='', image=None):
        if self.page:
            self.page.destroy()
        self.page = tk.Frame(self.w, bg=BACK)
        self.page.place(relx=.5, rely=.5, anchor='center')
        if image:
            self.icon = tk.PhotoImage(file=core.kit('icons', image + '-256.png')).subsample(2)
            tk.Label(self.page, image=self.icon, bg=BACK).pack(pady=(0, 8))
        tk.Label(self.page, text=title, bg=BACK, fg=TEXT, font=(FONT, 24, 'bold'), wraplength=W - 60).pack()
        if text:
            tk.Label(self.page, text=text, bg=BACK, fg=DIM, font=(FONT, 14), wraplength=W - 80).pack(pady=(6, 0))
        tk.Frame(self.page, bg=BACK, height=22).pack()
    def button(self, text, go, main=True):
        Button(self.page, text, go, main).pack(fill='x', pady=5, ipadx=20)

    def start(self, problem=None):
        self.new('Dragon Ball Z Converter', problem or 'Infinite World (USA) or Budokai 4')
        self.button('Choose the game (.iso)', self.choose)
    def choose(self):
        iso = filedialog.askopenfilename(parent=self.w, title='Choose the game', filetypes=[('Disc image', '*.iso *.ISO'), ('All files', '*')])
        if iso:
            self.read(iso)
    def read(self, iso):
        self.new('Reading the game')
        self.work(lambda: core.which(iso), lambda r: self.found(iso, *r), self.start)
    def found(self, iso, game, name):
        self.iso, self.game, self.name = iso, game, name
        self.new(name, os.path.basename(iso), game)
        self.button('Convert', self.where)
        self.button('Another game', self.choose, False)
    def where(self):
        self.new('Where will you play?', self.name)
        if core.WIN or core.MAC:
            self.button('Install on this ' + ('PC' if core.WIN else 'Mac'), lambda: self.convert('win' if core.WIN else 'mac', None))
        self.button('Make an .apk for the AYN Thor', self.apk)
        self.button('Back', lambda: self.found(self.iso, self.game, self.name), False)
    def apk(self):
        out = filedialog.asksaveasfilename(parent=self.w, title='Save the .apk', defaultextension='.apk', initialfile=self.name.replace(':', '') + '.apk')
        if out:
            self.convert('android', out)
    def convert(self, target, out):
        self.new(self.name, 'This takes a few minutes.', self.game)
        bar = tk.Frame(self.page, bg=CARD, width=420, height=12)
        bar.pack()
        fill = tk.Frame(bar, bg=ORANGE, width=1, height=12)
        fill.place(x=0, y=0)
        label = tk.Label(self.page, text='', bg=BACK, fg=DIM, font=(FONT, 14))
        label.pack(pady=10)
        def tell(text, part):
            self.mail.put(lambda: (label.config(text=text), fill.config(width=max(1, int(420 * part)))))
        self.work(lambda: core.convert(self.iso, target, out, tell), lambda r: self.done(target, r), self.start)
    def done(self, target, made):
        if target == 'android':
            self.new('Done!', 'Copy the .apk and the .iso to the AYN Thor. Install the .apk, open it and choose the .iso.', self.game)
            self.button('Show the .apk', lambda: self.show(made))
        else:
            self.new('Done!', self.name + ' is installed.', self.game)
            self.button('Play', lambda: self.open(made))
        self.button('Convert again', self.start, False)

    # ---- helpers
    def show(self, path):
        subprocess.Popen(['explorer', '/select,', os.path.normpath(path)] if core.WIN else ['open', '-R', path])
    def open(self, path):
        subprocess.Popen([path], cwd=os.path.dirname(path)) if core.WIN else subprocess.Popen(['open', path])
    def work(self, do, then, fail):
        """do: out of the window's thread; then / fail: in it"""
        def run():
            try:
                r = do()
                self.mail.put(lambda: then(r))
            except core.Problem as e:
                text = str(e)
                self.mail.put(lambda: fail(text))
            except Exception as e:
                text = 'Something went wrong: %s' % e
                self.mail.put(lambda: fail(text))
        threading.Thread(target=run, daemon=True).start()
    def listen(self):
        while not self.mail.empty():
            try:
                self.mail.get()()
            except tk.TclError:      # (a page already gone)
                pass
        self.w.after(50, self.listen)

if __name__ == '__main__':
    App().w.mainloop()
