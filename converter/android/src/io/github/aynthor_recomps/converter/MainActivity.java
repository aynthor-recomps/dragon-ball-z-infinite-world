package io.github.aynthor_recomps.converter;

import android.app.Activity;
import android.app.PendingIntent;
import android.content.Intent;
import android.content.pm.PackageInstaller;
import android.net.Uri;
import android.os.Bundle;
import android.os.ParcelFileDescriptor;
import android.system.Os;
import android.view.Gravity;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.util.Map;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/** Choose the disc image; its game is made here (converter/core.py, in Python) and installed. */
public class MainActivity extends Activity {
    private static final int PICK = 1, ALLOW = 2;
    private static final String INSTALLED = "installed";
    private LinearLayout page;
    private TextView title, text;
    private ProgressBar bar;
    private String game, pack;
    private boolean busy;

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        page = new LinearLayout(this);
        page.setOrientation(LinearLayout.VERTICAL);
        page.setGravity(Gravity.CENTER);
        page.setBackgroundColor(0xFF0E1430);
        page.setPadding(48, 48, 48, 48);
        setContentView(page);
        start(null);
    }

    /* ---- pages */
    private void show(String a, String b) {
        page.removeAllViews();
        title = label(28, 0xFFFFFFFF);
        text = label(18, 0xFF9AA3CF);
        title.setText(a);
        text.setText(b);
        text.setPadding(0, 16, 0, 40);
        bar = null;
    }
    private TextView label(int size, int colour) {
        TextView t = new TextView(this);
        t.setTextSize(size);
        t.setTextColor(colour);
        t.setGravity(Gravity.CENTER);
        page.addView(t);
        return t;
    }
    private void button(String name, Runnable go) {
        Button k = new Button(this);
        k.setText(name);
        k.setAllCaps(false);
        k.setTextSize(18);
        k.setOnClickListener(v -> go.run());
        page.addView(k, new LinearLayout.LayoutParams(-2, -2));
        if (page.getChildCount() == 3) k.requestFocus();
    }
    private void start(String problem) {
        busy = false;
        getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        show("Dragon Ball Z Converter", problem != null ? problem : "Infinite World (USA) or Budokai 4");
        button("Choose the game (.iso)", this::choose);
    }
    private void choose() {
        startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"), PICK);
    }
    private void progress() {
        busy = true;
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        show(game, "Getting ready");
        bar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        bar.setMax(1000);
        page.addView(bar, new LinearLayout.LayoutParams(getResources().getDisplayMetrics().widthPixels / 2, -2));
        TextView t = label(16, 0xFF9AA3CF);
        t.setPadding(0, 40, 0, 0);
        t.setText("This takes some minutes. Keep this app open.");
    }
    private void on(Runnable r) { runOnUiThread(() -> { if (!isDestroyed()) r.run(); }); }
    @Override public void onBackPressed() { if (!busy) super.onBackPressed(); }

    /* ---- the disc */
    @Override protected void onActivityResult(int req, int res, Intent d) {
        if (req == ALLOW) { if (game != null && !busy) allowed(); return; }
        if (req != PICK || res != RESULT_OK || d == null || d.getData() == null || busy) return;
        Uri u = d.getData();
        try {
            String boot = executable(u);
            if (boot == null) { start("This is neither Infinite World (USA version) nor Budokai 4.\nChoose another .iso"); return; }
            boolean b4 = boot.equals("SLES_444.44");
            game = b4 ? "Dragon Ball Z: Budokai 4" : "Dragon Ball Z: Infinite World";
            pack = "io.github.aynthor_recomps." + (b4 ? "budokai4" : "infiniteworld");
            show(game, "");
            button("Convert and install", this::allowed);
            button("Another game", this::choose);
        } catch (Exception e) { start("This file cannot be read: " + e.getMessage()); }
    }
    private static long le(byte[] b, int at) { return (b[at] & 255) | (b[at + 1] & 255) << 8 | (b[at + 2] & 255) << 16 | (long) (b[at + 3] & 255) << 24; }
    /** Python cannot open what the player chose: the parts of the disc it reads are copied, each in its place, to disc.iso */
    private String executable(Uri u) throws Exception {
        try (ParcelFileDescriptor f = getContentResolver().openFileDescriptor(u, "r");
             RandomAccessFile out = new RandomAccessFile(new File(getFilesDir(), "disc.iso"), "rw")) {
            out.setLength(0);
            byte[] v = part(f, out, 16 * 2048L, 2048);
            if (v[1] != 'C' || v[2] != 'D' || v[3] != '0') return null;
            byte[] d = part(f, out, le(v, 158) * 2048, (int) Math.min(le(v, 166), 1 << 18));
            for (int i = 0; i + 33 < d.length; ) {
                int n = d[i] & 255;
                if (n == 0) { i = (i / 2048 + 1) * 2048; continue; }
                String name = new String(d, i + 33, d[i + 32] & 255, "ISO-8859-1").split(";")[0];
                if (name.equals("SLUS_218.42") || name.equals("SLES_444.44")) {
                    part(f, out, le(d, i + 2) * 2048, (int) Math.min(le(d, i + 10), 1 << 24));
                    return name;
                }
                i += n;
            }
            return null;
        }
    }
    private static byte[] part(ParcelFileDescriptor f, RandomAccessFile out, long at, int n) throws Exception {
        byte[] b = new byte[n];
        for (int k = 0; k < n; ) {
            int r = Os.pread(f.getFileDescriptor(), b, k, n - k, at + k);
            if (r <= 0) break;
            k += r;
        }
        out.seek(at);
        out.write(b);
        return b;
    }

    /* ---- the conversion */
    private void allowed() {
        if (getPackageManager().canRequestPackageInstalls()) { progress(); new Thread(this::convert).start(); return; }
        show("One permission first", "Android must let this app install the game.\nTurn on \"Allow from this source\" and come back.");
        button("Open the setting", () -> startActivityForResult(new Intent(android.provider.Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:" + getPackageName())), ALLOW));
    }
    private File made() { return new File(getFilesDir(), "game.apk"); }
    private void convert() {
        try {
            File kit = new File(getFilesDir(), "kit"), done = new File(kit, "ready");
            String version = String.valueOf(getPackageManager().getPackageInfo(getPackageName(), 0).lastUpdateTime);
            if (!done.exists() || done.length() != version.length() || !version.equals(new BufferedReader(new InputStreamReader(new FileInputStream(done))).readLine())) {
                unpack(kit);
                try (OutputStream o = new FileOutputStream(done)) { o.write(version.getBytes()); }
            }
            File out = made();
            String bin = getApplicationInfo().nativeLibraryDir;
            ProcessBuilder p = new ProcessBuilder(bin + "/libpy.so", kit + "/converter/app.py", "convert", getFilesDir() + "/disc.iso", "android", out.getPath());
            Map<String, String> e = p.environment();
            e.put("LD_LIBRARY_PATH", bin);
            e.put("PYTHONHOME", kit + "/python");
            e.put("IW_KIT", kit.getPath());
            e.put("IW_WORK", getFilesDir() + "/work");
            e.put("IW_ZIG", bin + "/libzig.so");
            e.put("IW_JOBS", String.valueOf(Math.max(2, Math.min(6, Runtime.getRuntime().availableProcessors() - 2))));
            e.put("HOME", getFilesDir().getPath());
            e.put("TMPDIR", getCacheDir().getPath());
            Process q = p.redirectErrorStream(true).start();
            BufferedReader r = new BufferedReader(new InputStreamReader(q.getInputStream()));
            String last = "";
            for (String s; (s = r.readLine()) != null; ) {
                android.util.Log.i("converter", s);
                if (s.startsWith("0.") && s.length() > 6) {
                    int at = Math.round(Float.parseFloat(s.substring(0, 5)) * 1000);
                    String what = s.substring(6);
                    on(() -> { if (bar != null) { bar.setProgress(at); text.setText(what); } });
                } else if (!s.trim().isEmpty()) last = s;
            }
            if (q.waitFor() != 0) throw new Exception(last.replaceFirst("^problem ", ""));
            on(() -> { if (bar != null) { bar.setProgress(1000); text.setText("Installing"); } });
            install(out);
        } catch (Exception e) {
            android.util.Log.e("converter", "failed", e);
            on(() -> start("It did not work: " + e.getMessage()));
        }
    }
    private void unpack(File kit) throws Exception {
        String root = kit.getCanonicalPath() + "/";
        byte[] b = new byte[1 << 16];
        try (InputStream in = getAssets().open("kit.zip"); ZipInputStream z = new ZipInputStream(in)) {
            for (ZipEntry e; (e = z.getNextEntry()) != null; ) {
                File f = new File(kit, e.getName());
                if (e.isDirectory() || !f.getCanonicalPath().startsWith(root)) continue;
                f.getParentFile().mkdirs();
                try (OutputStream o = new FileOutputStream(f)) { for (int n; (n = z.read(b)) > 0; ) o.write(b, 0, n); }
            }
        }
    }

    /* ---- the installation: Android asks the player */
    private void install(File apk) throws Exception {
        PackageInstaller pi = getPackageManager().getPackageInstaller();
        int id = pi.createSession(new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL));
        try (PackageInstaller.Session s = pi.openSession(id)) {
            try (OutputStream o = s.openWrite("game", 0, apk.length()); InputStream in = new FileInputStream(apk)) {
                byte[] b = new byte[1 << 16];
                for (int n; (n = in.read(b)) > 0; ) o.write(b, 0, n);
                s.fsync(o);
            }
            Intent i = new Intent(this, MainActivity.class).setAction(INSTALLED);
            int flags = PendingIntent.FLAG_UPDATE_CURRENT | (android.os.Build.VERSION.SDK_INT >= 31 ? PendingIntent.FLAG_MUTABLE : 0);
            s.commit(PendingIntent.getActivity(this, 0, i, flags).getIntentSender());
        }
    }
    @Override protected void onNewIntent(Intent i) {
        super.onNewIntent(i);
        if (!INSTALLED.equals(i.getAction())) return;
        int st = i.getIntExtra(PackageInstaller.EXTRA_STATUS, PackageInstaller.STATUS_FAILURE);
        if (st == PackageInstaller.STATUS_PENDING_USER_ACTION) {
            Intent ask = i.getParcelableExtra(Intent.EXTRA_INTENT);
            if (ask != null) startActivity(ask);
        } else if (st == PackageInstaller.STATUS_SUCCESS) {
            busy = false;
            made().delete();
            show("Done!", game + " is installed.\nOpen it and choose the same .iso");
            button("Play", () -> {
                Intent go = getPackageManager().getLaunchIntentForPackage(pack);
                if (go != null) startActivity(go.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
            });
            button("Convert another", () -> start(null));
        } else if (st == PackageInstaller.STATUS_FAILURE_CONFLICT || st == PackageInstaller.STATUS_FAILURE_INCOMPATIBLE)
            start("An older " + game + " is in the way.\nRemove it (its saves go with it) and convert again.");
        else {
            busy = false;
            show("The game was not installed", st == PackageInstaller.STATUS_FAILURE_ABORTED ? "" : String.valueOf(i.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE)));
            button("Try again", () -> new Thread(() -> { try { install(made()); } catch (Exception e) { on(() -> start(e.getMessage())); } }).start());
            button("Start over", () -> start(null));
        }
    }
}
