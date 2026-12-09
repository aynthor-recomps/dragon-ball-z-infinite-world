package io.github.aynthor_recomps.infiniteworld;

import android.app.Activity;
import android.app.Presentation;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ApplicationInfo;
import android.hardware.display.DisplayManager;
import android.net.Uri;
import android.os.Bundle;
import android.os.ParcelFileDescriptor;
import android.view.Display;
import android.view.Gravity;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.io.File;

/** The game on the top screen, the touch panel on the bottom one. The rest is in app_android.c. */
public class MainActivity extends Activity implements DisplayManager.DisplayListener {
    static { System.loadLibrary("infinite-world"); }
    static native void start(String data, int disc, String script);
    static native void top(Surface s);
    static native void bottom(Surface s);
    static native void touch(float x, float y);
    static native void pad(int buttons, int sticks);
    static native void pause(boolean on);

    private static final int PICK = 1;
    private static boolean started;
    private Bottom bottom;
    private FrameLayout root;
    private int keys, axes, sticks = 0x80808080;

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().getAttributes().layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        root = new FrameLayout(this);
        root.setBackgroundColor(0xFF000000);
        setContentView(root);
        getSystemService(DisplayManager.class).registerDisplayListener(this, null);
        File own = new File(getExternalFilesDir(null), "disc.iso");
        String saved = getPreferences(MODE_PRIVATE).getString("disc", null);
        if (own.exists()) play(-1);
        else if (saved == null || !open(Uri.parse(saved))) ask(null);
    }

    /* ---- the disc */
    private void ask(String problem) {
        LinearLayout l = new LinearLayout(this);
        l.setOrientation(LinearLayout.VERTICAL);
        l.setGravity(Gravity.CENTER);
        TextView t = new TextView(this);
        t.setTextSize(22);
        t.setTextColor(0xFFFFFFFF);
        t.setGravity(Gravity.CENTER);
        t.setPadding(40, 0, 40, 40);
        t.setText(problem != null ? problem : "Choose your own copy of the game, the .iso\n" + (budokai() ? "(Budokai 4)" : "(Infinite World, USA version)"));
        Button k = new Button(this);
        k.setText("Choose the .iso");
        k.setOnClickListener(v -> startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"), PICK));
        l.addView(t);
        l.addView(k, new LinearLayout.LayoutParams(-2, -2));
        root.removeAllViews();
        root.addView(l);
        k.requestFocus();
    }
    @Override protected void onActivityResult(int req, int res, Intent d) {
        if (req != PICK || res != RESULT_OK || d == null || d.getData() == null || started) return;
        Uri u = d.getData();
        try { getContentResolver().takePersistableUriPermission(u, Intent.FLAG_GRANT_READ_URI_PERMISSION); } catch (SecurityException e) { /* this time only */ }
        if (open(u)) getPreferences(MODE_PRIVATE).edit().putString("disc", u.toString()).apply();
        else ask((budokai() ? "This is not Budokai 4." : "This is not the USA version of Infinite World (SLUS-21842).") + "\nChoose another .iso");
    }
    private boolean open(Uri u) {
        try {
            ParcelFileDescriptor f = getContentResolver().openFileDescriptor(u, "r");
            if (f == null) return false;
            if (!isGame(f)) { f.close(); return false; }
            play(f.detachFd());
            return true;
        } catch (Exception e) { return false; }
    }
    /* which of the games this app is (android/base-apk.sh) */
    private boolean budokai() { return getPackageName().endsWith("budokai4"); }
    private boolean isGame(ParcelFileDescriptor f) throws Exception {   /* the disc's first folder names the program */
        byte[] b = new byte[2048];
        if (android.system.Os.pread(f.getFileDescriptor(), b, 0, 2048, 16 * 2048L) != 2048 || b[1] != 'C' || b[2] != 'D') return false;
        long at = ((b[158] & 255) | (b[159] & 255) << 8 | (b[160] & 255) << 16 | (long) (b[161] & 255) << 24) * 2048;
        byte[] d = new byte[2048];
        android.system.Os.pread(f.getFileDescriptor(), d, 0, 2048, at);
        return new String(d, "ISO-8859-1").contains(budokai() ? "SLES_444.44" : "SLUS_218.42");
    }

    /* ---- the two screens */
    private void play(int disc) {
        root.removeAllViews();
        SurfaceView v = new SurfaceView(this);
        v.getHolder().setFixedSize(1920, 1080);
        v.getHolder().addCallback(new SurfaceHolder.Callback() {
            @Override public void surfaceCreated(SurfaceHolder h) {}
            @Override public void surfaceChanged(SurfaceHolder h, int f, int w, int hh) { top(h.getSurface()); }
            @Override public void surfaceDestroyed(SurfaceHolder h) { top(null); }
        });
        root.addView(new Wide(this, v), new FrameLayout.LayoutParams(-1, -1));
        v.setFocusableInTouchMode(true);   /* (else the first button after a touch is lost) */
        v.requestFocus();
        showBottom();
        if (started) return;
        started = true;
        boolean test = (getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE) != 0;
        start(getExternalFilesDir(null).getPath(), disc, test ? getIntent().getStringExtra("pad") : null);
    }
    private static class Wide extends FrameLayout {   /* 16:9, black round it */
        private final View v;
        Wide(Context c, View v) { super(c); this.v = v; addView(v); }
        @Override protected void onLayout(boolean ch, int l, int t, int r, int b) {
            int w = r - l, h = b - t, vw = Math.min(w, h * 16 / 9), vh = vw * 9 / 16;
            v.layout((w - vw) / 2, (h - vh) / 2, (w + vw) / 2, (h + vh) / 2);
        }
    }
    private void showBottom() {
        Display[] ds = getSystemService(DisplayManager.class).getDisplays();
        Display d = null;
        for (Display q : ds) if (q.getDisplayId() != getWindowManager().getDefaultDisplay().getDisplayId() && d == null) d = q;
        if (bottom != null && (d == null || bottom.getDisplay().getDisplayId() != d.getDisplayId())) { bottom.dismiss(); bottom = null; }
        if (d == null || bottom != null) return;
        bottom = new Bottom(this, d);
        try { bottom.show(); } catch (WindowManager.InvalidDisplayException e) { bottom = null; }
    }
    private static class Bottom extends Presentation {
        Bottom(Context c, Display d) { super(c, d, android.R.style.Theme_Black_NoTitleBar_Fullscreen); }
        @Override protected void onCreate(Bundle b) {
            super.onCreate(b);
            /* the buttons keep going to the game after a touch here */
            getWindow().addFlags(WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE | WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            SurfaceView v = new SurfaceView(getContext());
            v.getHolder().setFixedSize(1240, 1080);
            v.getHolder().addCallback(new SurfaceHolder.Callback() {
                @Override public void surfaceCreated(SurfaceHolder h) {}
                @Override public void surfaceChanged(SurfaceHolder h, int f, int w, int hh) { bottom(h.getSurface()); }
                @Override public void surfaceDestroyed(SurfaceHolder h) { bottom(null); }
            });
            v.setOnTouchListener((w, e) -> {
                if (e.getActionMasked() == MotionEvent.ACTION_DOWN) touch(e.getX() / w.getWidth(), e.getY() / w.getHeight());
                return true;
            });
            setContentView(v);
            MainActivity.hide(getWindow().getDecorView());
        }
        static void bottom(Surface s) { MainActivity.bottom(s); }
    }
    @SuppressWarnings("deprecation")
    static void hide(View v) {
        v.setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }
    @Override public void onDisplayAdded(int id) { if (started) showBottom(); }
    @Override public void onDisplayRemoved(int id) { if (started) showBottom(); }
    @Override public void onDisplayChanged(int id) {}
    @Override public void onWindowFocusChanged(boolean on) {
        super.onWindowFocusChanged(on);
        if (on) hide(getWindow().getDecorView()); else release();
    }
    @Override protected void onStart() {
        super.onStart();
        if (started) { showBottom(); pause(false); }
    }
    @Override protected void onStop() {
        super.onStop();
        if (bottom != null) { bottom.dismiss(); bottom = null; }
        keys = axes = 0;
        if (started) { pad(0, 0x80808080); pause(true); }
    }
    @Override protected void onDestroy() {
        getSystemService(DisplayManager.class).unregisterDisplayListener(this);
        super.onDestroy();
        if (started) System.exit(0);   /* (the game's threads never end) */
    }

    /* ---- the buttons, as the PS2's */
    private static int bit(int k) {
        switch (k) {
            case KeyEvent.KEYCODE_DPAD_UP: return 0x1000;
            case KeyEvent.KEYCODE_DPAD_RIGHT: return 0x2000;
            case KeyEvent.KEYCODE_DPAD_DOWN: return 0x4000;
            case KeyEvent.KEYCODE_DPAD_LEFT: return 0x8000;
            case KeyEvent.KEYCODE_BUTTON_Y: return 0x0010;
            case KeyEvent.KEYCODE_BUTTON_B: return 0x0020;
            case KeyEvent.KEYCODE_BUTTON_A: return 0x0040;
            case KeyEvent.KEYCODE_BUTTON_X: return 0x0080;
            case KeyEvent.KEYCODE_BUTTON_L1: return 0x0004;
            case KeyEvent.KEYCODE_BUTTON_R1: return 0x0008;
            case KeyEvent.KEYCODE_BUTTON_L2: return 0x0001;
            case KeyEvent.KEYCODE_BUTTON_R2: return 0x0002;
            case KeyEvent.KEYCODE_BUTTON_START: return 0x0800;
            case KeyEvent.KEYCODE_BUTTON_SELECT: return 0x0100;
            default: return 0;
        }
    }
    @Override public boolean dispatchKeyEvent(KeyEvent e) {
        int b = bit(e.getKeyCode());
        if (!started || b == 0) return started && e.getKeyCode() == KeyEvent.KEYCODE_BACK || super.dispatchKeyEvent(e);   /* (Back does not close a fight) */
        if (e.getAction() == KeyEvent.ACTION_DOWN) keys |= b; else keys &= ~b;
        pad(keys | axes, sticks);
        return true;
    }
    /* a stick's axis, -1..1, with its dead zone (the device's own "flat", at least 0.15) */
    private static float stick(MotionEvent e, InputDevice d, int a) {
        InputDevice.MotionRange r = d == null ? null : d.getMotionRange(a, e.getSource());
        if (r == null) return 0;
        float v = e.getAxisValue(a), dz = Math.max(0.15f, r.getFlat());
        return Math.abs(v) < dz ? 0 : v;
    }
    private static int byte8(float v) { return Math.max(0, Math.min(255, Math.round(128 + v * 128))); }
    /* a trigger, 0..1: on LTRIGGER / BRAKE (0..1) or, on pads with no such axes, on Z / RZ (-1 at rest) */
    private static float trigger(MotionEvent e, InputDevice d, int a, int b, int z) {
        float v = Math.max(e.getAxisValue(a), e.getAxisValue(b));
        if (d != null && d.getMotionRange(a) == null && d.getMotionRange(b) == null && d.getMotionRange(z) != null) {
            InputDevice.MotionRange r = d.getMotionRange(z);
            v = (e.getAxisValue(z) - r.getMin()) / Math.max(1e-6f, r.getRange());
        }
        return v;
    }
    @Override public boolean dispatchGenericMotionEvent(MotionEvent e) {
        if (!started || (e.getSource() & InputDevice.SOURCE_JOYSTICK) != InputDevice.SOURCE_JOYSTICK) return super.dispatchGenericMotionEvent(e);
        InputDevice d = e.getDevice();
        float x = e.getAxisValue(MotionEvent.AXIS_HAT_X), y = e.getAxisValue(MotionEvent.AXIS_HAT_Y);
        axes = (y < -0.5f ? 0x1000 : 0) | (x > 0.5f ? 0x2000 : 0) | (y > 0.5f ? 0x4000 : 0) | (x < -0.5f ? 0x8000 : 0);
        if (trigger(e, d, MotionEvent.AXIS_LTRIGGER, MotionEvent.AXIS_BRAKE, MotionEvent.AXIS_Z) > 0.3f) axes |= 0x0001;
        if (trigger(e, d, MotionEvent.AXIS_RTRIGGER, MotionEvent.AXIS_GAS, MotionEvent.AXIS_RZ) > 0.3f) axes |= 0x0002;
        /* the right stick: Z / RZ on pads whose triggers have their own axes, else RX / RY (Z / RZ are then the triggers) */
        boolean own = d == null || d.getMotionRange(MotionEvent.AXIS_LTRIGGER) != null || d.getMotionRange(MotionEvent.AXIS_BRAKE) != null
            || d.getMotionRange(MotionEvent.AXIS_RX) == null;
        int rx = own ? MotionEvent.AXIS_Z : MotionEvent.AXIS_RX, ry = own ? MotionEvent.AXIS_RZ : MotionEvent.AXIS_RY;
        sticks = byte8(stick(e, d, rx)) | byte8(stick(e, d, ry)) << 8 | byte8(stick(e, d, MotionEvent.AXIS_X)) << 16 | byte8(stick(e, d, MotionEvent.AXIS_Y)) << 24;
        pad(keys | axes, sticks);
        return true;
    }
    /* nothing stays held when the game's window loses the buttons (a touch elsewhere, a system panel) */
    private void release() {
        keys = axes = 0;
        sticks = 0x80808080;
        if (started) pad(0, sticks);
    }
}
