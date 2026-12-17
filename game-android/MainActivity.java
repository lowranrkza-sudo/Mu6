package com.example.mygame;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.SharedPreferences;
import android.os.Bundle;
import android.widget.TextView;
import android.widget.LinearLayout;
import android.net.Uri;
import android.content.Intent;
import android.text.InputType;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowManager;
import android.view.inputmethod.BaseInputConnection;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputConnection;
import android.view.inputmethod.InputMethodManager;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.Toast;

import java.io.BufferedInputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.Charset;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

// หน้าจอเกม: SurfaceView ขนาดสัดส่วน 4:3 กลางจอ + ปุ่มควบคุมแบบ RoV
// ตัวเกมรันอยู่ในเธรดของตัวเองฝั่ง C++ (mu_platform.cpp) ที่นี่แค่ส่งพื้นผิว การสัมผัส และตัวอักษรไปให้
public class MainActivity extends Activity implements SurfaceHolder.Callback {
    static { System.loadLibrary("game"); nativeTextInit(); }
    static native void nativeTextInit();

    // ภาษาของข้อความในเกม: เกาหลี = x-windows-949, ไทย = windows-874
    static final String TEXT_CHARSET = "x-windows-949";

    // เรียกจาก mu_text.cpp: คืน [กว้าง 2 ไบต์][สูง 2 ไบต์][ความเข้มของจุด กว้าง x สูง]
    static byte[] rasterText(byte[] raw, int size, boolean bold) {
        Charset cs = Charset.forName(Charset.isSupported(TEXT_CHARSET) ? TEXT_CHARSET : "ISO-8859-1");
        String text = new String(raw, cs);
        android.graphics.Paint p = new android.graphics.Paint();
        p.setColor(0xFFFFFFFF);
        p.setTypeface(bold ? android.graphics.Typeface.DEFAULT_BOLD : android.graphics.Typeface.DEFAULT);
        p.setTextSize(size);
        android.graphics.Paint.FontMetrics m = p.getFontMetrics();
        p.setTextSize(size * size / (m.descent - m.ascent));   // ให้ความสูงรวมเท่า size
        m = p.getFontMetrics();
        int w = Math.max(1, Math.min(1024, (int) Math.ceil(p.measureText(text))));
        android.graphics.Bitmap bmp = android.graphics.Bitmap.createBitmap(w, size, android.graphics.Bitmap.Config.ALPHA_8);
        new android.graphics.Canvas(bmp).drawText(text, 0, -m.ascent, p);
        int stride = bmp.getRowBytes();
        java.nio.ByteBuffer buf = java.nio.ByteBuffer.allocate(stride * size);
        bmp.copyPixelsToBuffer(buf);
        bmp.recycle();
        byte[] out = new byte[4 + w * size];
        out[0] = (byte) w;
        out[1] = (byte) (w >> 8);
        out[2] = (byte) size;
        out[3] = (byte) (size >> 8);
        for (int y = 0; y < size; y++) System.arraycopy(buf.array(), y * stride, out, 4 + y * w, w);
        return out;
    }

    static native void nativeInit(String dataDir, String host, int port);
    static native void nativeSurface(Surface surface);
    static native void nativeTouch(int action, float x, float y, int viewW, int viewH);
    static native void nativeChar(int ch);
    static native void nativeKey(int vk, boolean down);
    static native void nativeWarp(int town);
    static native void nativeSkillMode(boolean on);
    static native void nativeJoystick(boolean on, float nx, float ny);
    static native void nativePotion(int kind);
    static native void nativeSoundPause(boolean pause);
    static native int[] nativeGetSkills();
    static native void nativeSelectSkill(int idx);
    static native String nativeGetSkillName(int skillId);

    // ลำดับต้องตรงกับ TOWNS ใน mu_server.cpp
    private static final String[] TOWNS = {
            "Lorencia", "Devias", "Noria",
            "Dungeon 1", "Dungeon 2", "Dungeon 3",
            "Lost Tower 1", "Lost Tower 3", "Lost Tower 5", "Lost Tower 7",
            "Atlans", "Tarkan", "Arena", "Icarus", "Devil Square",
            "Blood Castle 1", "Blood Castle 2", "Blood Castle 3",
            "Blood Castle 4", "Blood Castle 5", "Blood Castle 6"
    };

    // ที่อยู่เซิร์ฟเวอร์ (เปลี่ยนทีหลังได้) พอร์ต 44405 คือพอร์ตมาตรฐานของ Connect Server
    private static final String SERVER_HOST = "127.0.0.1";
    private static final int SERVER_PORT = 44405;

    private GameView view;

    // ปุ่มวงกลมสำหรับปุ่มโจมตีใหญ่, ปุ่มยาแดง/ยาฟ้า และช่องสกิล 5 ช่องแบบ RoV
    static class CircleBtnView extends View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint textPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        String label = "";
        String subLabel = "";
        boolean selected = false;
        boolean pressed = false;
        boolean enabledSkill = true;
        int fillColor = 0x881A2332;
        int pressedColor = 0xCC3B4D6B;
        int borderColor = 0xAAFFFFFF;
        int selectedBorderColor = 0xFFFFD54F;

        CircleBtnView(Context c, float textSp) {
            super(c);
            float sp = c.getResources().getDisplayMetrics().scaledDensity;
            textPaint.setColor(0xFFFFFFFF);
            textPaint.setTextAlign(Paint.Align.CENTER);
            textPaint.setTypeface(Typeface.DEFAULT_BOLD);
            textPaint.setTextSize(textSp * sp);
        }

        @Override protected void onDraw(Canvas cv) {
            float w = getWidth(), h = getHeight();
            float cx = w / 2f, cy = h / 2f;
            float r = Math.min(w, h) / 2f - 4f;

            paint.setStyle(Paint.Style.FILL);
            paint.setColor(pressed ? pressedColor : (enabledSkill ? fillColor : 0x5511161F));
            cv.drawCircle(cx, cy, r, paint);

            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(selected ? 6f : 3.5f);
            paint.setColor(selected ? selectedBorderColor : (enabledSkill ? borderColor : 0x44FFFFFF));
            cv.drawCircle(cx, cy, r, paint);

            textPaint.setColor(enabledSkill ? 0xFFFFFFFF : 0x66FFFFFF);
            Paint.FontMetrics fm = textPaint.getFontMetrics();
            if (subLabel != null && !subLabel.isEmpty()) {
                float mainY = cy - (fm.ascent + fm.descent) * 0.2f - r * 0.16f;
                cv.drawText(label, cx, mainY, textPaint);
                float oldSize = textPaint.getTextSize();
                textPaint.setTextSize(oldSize * 0.72f);
                textPaint.setColor(selected ? 0xFFFFD54F : 0xCCCFD8DC);
                cv.drawText(subLabel, cx, cy + r * 0.48f, textPaint);
                textPaint.setTextSize(oldSize);
            } else {
                float textY = cy - (fm.ascent + fm.descent) / 2f;
                cv.drawText(label, cx, textY, textPaint);
            }
        }
    }

    // ส่งตัวอักษร/ปุ่มจากคีย์บอร์ดเข้าเกม
    static void sendKey(KeyEvent e) {
        if (e.getAction() != KeyEvent.ACTION_DOWN) return;
        int code = e.getKeyCode();
        if (code == KeyEvent.KEYCODE_DEL) { nativeChar(8); return; }
        if (code == KeyEvent.KEYCODE_ENTER) { nativeChar(13); return; }
        if (code == KeyEvent.KEYCODE_TAB) { nativeChar(9); return; }
        if (code == KeyEvent.KEYCODE_DPAD_LEFT)  { nativeKey(0x25, true); nativeKey(0x25, false); return; }
        if (code == KeyEvent.KEYCODE_DPAD_UP)    { nativeKey(0x26, true); nativeKey(0x26, false); return; }
        if (code == KeyEvent.KEYCODE_DPAD_RIGHT) { nativeKey(0x27, true); nativeKey(0x27, false); return; }
        if (code == KeyEvent.KEYCODE_DPAD_DOWN)  { nativeKey(0x28, true); nativeKey(0x28, false); return; }
        int ch = e.getUnicodeChar();
        if (ch > 0) nativeChar(ch);
    }

    // จอยสติ๊กเดิน: ลากนิ้วไปทางที่อยากเดิน ปล่อยแล้วหยุด
    static class JoyView extends View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private float kx, ky;          // ตำแหน่งปุ่มกลม (-1..1)
        private boolean down;
        JoyView(Context c) { super(c); }

        @Override protected void onDraw(Canvas cv) {
            float w = getWidth(), h = getHeight(), r = Math.min(w, h) / 2f;
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(0x44FFFFFF);
            cv.drawCircle(w / 2, h / 2, r - 4, paint);
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(4f);
            paint.setColor(0x88FFFFFF);
            cv.drawCircle(w / 2, h / 2, r - 4, paint);
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(down ? 0xCCFFFFFF : 0x88FFFFFF);
            cv.drawCircle(w / 2 + kx * r * 0.6f, h / 2 + ky * r * 0.6f, r * 0.32f, paint);
        }

        @Override public boolean onTouchEvent(MotionEvent e) {
            int a = e.getActionMasked();
            if (a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_CANCEL) {
                down = false; kx = ky = 0;
                nativeJoystick(false, 0, 0);
                invalidate();
                return true;
            }
            float r = Math.min(getWidth(), getHeight()) / 2f;
            float dx = (e.getX() - getWidth() / 2f) / r, dy = (e.getY() - getHeight() / 2f) / r;
            float len = (float) Math.sqrt(dx * dx + dy * dy);
            if (len > 1f) { dx /= len; dy /= len; len = 1f; }
            if (len < 0.18f) {          // ใกล้กลางมาก = ยังไม่เดิน
                if (down) { nativeJoystick(false, 0, 0); down = false; }
                kx = dx; ky = dy; invalidate();
                return true;
            }
            down = true; kx = dx; ky = dy;
            nativeJoystick(true, dx / len, dy / len);   // ทิศอย่างเดียว (ความแรงไม่มีผล)
            invalidate();
            return true;
        }
    }

    static class GameView extends SurfaceView {
        GameView(Context c) {
            super(c);
            setFocusable(true);
            setFocusableInTouchMode(true);
        }

        @Override public boolean onCheckIsTextEditor() { return true; }

        @Override public InputConnection onCreateInputConnection(EditorInfo out) {
            out.inputType = InputType.TYPE_CLASS_TEXT
                    | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD
                    | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS;
            out.imeOptions = EditorInfo.IME_ACTION_NONE | EditorInfo.IME_FLAG_NO_FULLSCREEN;
            return new BaseInputConnection(this, false) {
                @Override public boolean commitText(CharSequence t, int newCursor) {
                    for (int i = 0; i < t.length(); i++) nativeChar(t.charAt(i));
                    return true;
                }
                @Override public boolean deleteSurroundingText(int before, int after) {
                    for (int i = 0; i < before; i++) nativeChar(8);
                    return true;
                }
                @Override public boolean sendKeyEvent(KeyEvent e) {
                    sendKey(e);
                    return true;
                }
            };
        }
    }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        // โฟลเดอร์ข้อมูลเกม: เอาโฟลเดอร์ Data ของ MU มาวางในนี้ (ดู README ของโปรเจกต์)
        File dir = getExternalFilesDir(null);
        if (dir == null) dir = getFilesDir();
        File mu = new File(dir, "MU");
        mu.mkdirs();
        // ยังไม่มีไฟล์เกม: แสดงหน้านำเข้าก่อน (ไม่เริ่มเกม จะได้ไม่เด้ง)
        if (!hasData(mu)) { showImport(mu); return; }
        nativeInit(mu.getAbsolutePath(), SERVER_HOST, SERVER_PORT);

        final FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(0xFF000000);

        view = new GameView(this);
        view.getHolder().addCallback(this);
        view.setOnTouchListener(new View.OnTouchListener() {
            @Override public boolean onTouch(View v, MotionEvent e) {
                int a = e.getActionMasked();
                if (a == MotionEvent.ACTION_DOWN || a == MotionEvent.ACTION_UP
                        || a == MotionEvent.ACTION_MOVE || a == MotionEvent.ACTION_CANCEL) {
                    nativeTouch(a, e.getX(), e.getY(), v.getWidth(), v.getHeight());
                }
                return true;
            }
        });
        root.addView(view, new FrameLayout.LayoutParams(1, 1, Gravity.CENTER));

        final float dp = getResources().getDisplayMetrics().density;

        // ปุ่มแป้นพิมพ์ (ดีไซน์วงกลมขอบทองเหมือนปุ่มยา มุมบนขวาข้างปุ่มวาร์ป)
        final CircleBtnView kb = new CircleBtnView(this, 9.5f);
        kb.label = "แป้นพิมพ์";
        kb.fillColor = 0x99263238;
        kb.pressedColor = 0xDD455A64;
        kb.borderColor = 0xFFFFCA28;
        kb.setOnTouchListener(new View.OnTouchListener() {
            @Override public boolean onTouch(View v, MotionEvent e) {
                int a = e.getActionMasked();
                if (a == MotionEvent.ACTION_DOWN) {
                    kb.pressed = true;
                    kb.setScaleX(0.92f);
                    kb.setScaleY(0.92f);
                    kb.invalidate();
                } else if (a == MotionEvent.ACTION_UP) {
                    kb.pressed = false;
                    kb.setScaleX(1f);
                    kb.setScaleY(1f);
                    kb.invalidate();
                    view.requestFocus();
                    view.post(new Runnable() {
                        @Override public void run() {
                            InputMethodManager imm = (InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE);
                            if (imm != null) imm.showSoftInput(view, InputMethodManager.SHOW_FORCED);
                        }
                    });
                } else if (a == MotionEvent.ACTION_CANCEL) {
                    kb.pressed = false;
                    kb.setScaleX(1f);
                    kb.setScaleY(1f);
                    kb.invalidate();
                }
                return true;
            }
        });
        int topBtnSize = (int) (48 * dp);
        FrameLayout.LayoutParams kblp = new FrameLayout.LayoutParams(topBtnSize, topBtnSize, Gravity.TOP | Gravity.END);
        kblp.rightMargin = (int) (74 * dp);
        kblp.topMargin = (int) (10 * dp);
        root.addView(kb, kblp);

        // ปุ่มคัดลอก log ตอนเกมกำลังรันอยู่ (เฉพาะข้อความของเกมและข้อความตอนเด้ง)
        Button lg = new Button(this);
        lg.setText("คัดลอก log");
        lg.setAlpha(0.6f);
        lg.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View b) { copyLog(); }
        });
        root.addView(lg, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM | Gravity.START));

        // ปุ่มวาร์ป (ดีไซน์วงกลมขอบทองเหมือนปุ่มยา มุมบนขวา)
        final CircleBtnView wp = new CircleBtnView(this, 11f);
        wp.label = "วาร์ป";
        wp.fillColor = 0x991E3A4C;
        wp.pressedColor = 0xDD2E5B75;
        wp.borderColor = 0xFFFFCA28;
        wp.setOnTouchListener(new View.OnTouchListener() {
            @Override public boolean onTouch(View v, MotionEvent e) {
                int a = e.getActionMasked();
                if (a == MotionEvent.ACTION_DOWN) {
                    wp.pressed = true;
                    wp.setScaleX(0.92f);
                    wp.setScaleY(0.92f);
                    wp.invalidate();
                } else if (a == MotionEvent.ACTION_UP) {
                    wp.pressed = false;
                    wp.setScaleX(1f);
                    wp.setScaleY(1f);
                    wp.invalidate();
                    new AlertDialog.Builder(MainActivity.this)
                            .setTitle("วาร์ปไปเมือง")
                            .setItems(TOWNS, new DialogInterface.OnClickListener() {
                                @Override public void onClick(DialogInterface d, int which) {
                                    nativeWarp(which);
                                    hideSystemBars();
                                }
                            }).show();
                } else if (a == MotionEvent.ACTION_CANCEL) {
                    wp.pressed = false;
                    wp.setScaleX(1f);
                    wp.setScaleY(1f);
                    wp.invalidate();
                }
                return true;
            }
        });
        FrameLayout.LayoutParams wplp = new FrameLayout.LayoutParams(topBtnSize, topBtnSize, Gravity.TOP | Gravity.END);
        wplp.rightMargin = (int) (18 * dp);
        wplp.topMargin = (int) (10 * dp);
        root.addView(wp, wplp);

        // ---------- ระบบปุ่มโจมตี + ช่องสกิล 5 ช่องแบบ RoV (มุมขวาล่าง) ----------
        root.setMotionEventSplittingEnabled(true);
        final Handler skH = new Handler(Looper.getMainLooper());
        final long[] atkDown = new long[1];
        final Runnable releaseSkillMode = new Runnable() {
            @Override public void run() { nativeSkillMode(false); }
        };

        // 1) ปุ่มโจมตีใหญ่มุมขวาล่าง: ใช้สกิลที่เลือกอยู่ต่อเนื่อง + ล็อกเป้ามอนสเตอร์ใกล้สุด
        final CircleBtnView atkBtn = new CircleBtnView(this, 16f);
        atkBtn.label = "โจมตี";
        atkBtn.fillColor = 0x998E2424;
        atkBtn.pressedColor = 0xDDD32F2F;
        atkBtn.borderColor = 0xFFFFCA28;
        atkBtn.setOnTouchListener(new View.OnTouchListener() {
            @Override public boolean onTouch(View b, MotionEvent e) {
                int a = e.getActionMasked();
                if (a == MotionEvent.ACTION_DOWN) {
                    skH.removeCallbacks(releaseSkillMode);
                    atkDown[0] = SystemClock.uptimeMillis();
                    atkBtn.pressed = true;
                    atkBtn.setScaleX(0.93f);
                    atkBtn.setScaleY(0.93f);
                    atkBtn.invalidate();
                    nativeSkillMode(true);
                } else if (a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_CANCEL) {
                    atkBtn.pressed = false;
                    atkBtn.setScaleX(1f);
                    atkBtn.setScaleY(1f);
                    atkBtn.invalidate();
                    long held = SystemClock.uptimeMillis() - atkDown[0];
                    skH.postDelayed(releaseSkillMode, Math.max(0, 280 - held));
                }
                return true;
            }
        });
        int atkSize = (int) (82 * dp);
        FrameLayout.LayoutParams atkLp = new FrameLayout.LayoutParams(atkSize, atkSize, Gravity.BOTTOM | Gravity.END);
        atkLp.rightMargin = (int) (18 * dp);
        atkLp.bottomMargin = (int) (18 * dp);
        root.addView(atkBtn, atkLp);

        // 2) ช่องสกิลกลม 5 ช่องเรียงเป็นโค้งรอบปุ่มโจมตี
        // - แตะช่อง: ใช้สกิลนั้นทันที + ล็อกเป้ามอนสเตอร์ที่ใกล้ที่สุด
        // - กดค้างที่ช่อง: เปิดรายการสกิลที่มีทั้งหมดให้เลือกตั้งลงช่องนี้เองได้ (บันทึกลงเครื่อง)
        final int SLOT_COUNT = 5;
        final SharedPreferences prefs = getSharedPreferences("mu_rov_skills", MODE_PRIVATE);
        final CircleBtnView[] skillSlots = new CircleBtnView[SLOT_COUNT];
        final int[] customSkillId = new int[SLOT_COUNT];
        for (int k = 0; k < SLOT_COUNT; k++) {
            customSkillId[k] = prefs.getInt("slot_" + k, 0);
        }
        final int[] slotSkillIdx = new int[]{-1, -1, -1, -1, -1};
        final int[] slotSkillId = new int[]{0, 0, 0, 0, 0};
        final int[] lastSkillsData = new int[21];

        final Runnable refreshSkills = new Runnable() {
            @Override public void run() {
                int[] data = nativeGetSkills();
                if (data == null || data.length < 21) return;
                System.arraycopy(data, 0, lastSkillsData, 0, 21);
                int cur = data[20];

                // เก็บ index ของสกิลที่ไม่ซ้ำไว้เป็นค่าเริ่มต้นสำหรับช่องที่ยังไม่ได้ตั้งเอง
                List<Integer> avail = new ArrayList<>();
                for (int i = 0; i < 20; i++) {
                    if (data[i] != 0) avail.add(i);
                }

                for (int k = 0; k < SLOT_COUNT; k++) {
                    int chosenIdx = -1;
                    int chosenId = 0;
                    if (customSkillId[k] > 0) {
                        for (int i = 0; i < 20; i++) {
                            if (data[i] == customSkillId[k]) {
                                chosenIdx = i;
                                chosenId = data[i];
                                break;
                            }
                        }
                    } else if (k < avail.size()) {
                        chosenIdx = avail.get(k);
                        chosenId = data[chosenIdx];
                    }

                    slotSkillIdx[k] = chosenIdx;
                    slotSkillId[k] = chosenId;

                    CircleBtnView sb = skillSlots[k];
                    if (sb == null) continue;
                    if (chosenIdx >= 0 && chosenId > 0) {
                        sb.enabledSkill = true;
                        String sname = nativeGetSkillName(chosenId);
                        if (sname != null && !sname.isEmpty()) {
                            sb.label = sname.length() > 5 ? sname.substring(0, 5) : sname;
                            sb.subLabel = "#" + chosenId;
                        } else {
                            sb.label = "S" + (k + 1);
                            sb.subLabel = "#" + chosenId;
                        }
                        sb.selected = (chosenIdx == cur);
                    } else {
                        sb.enabledSkill = false;
                        sb.label = String.valueOf(k + 1);
                        sb.subLabel = customSkillId[k] > 0 ? ("#" + customSkillId[k]) : "";
                        sb.selected = false;
                    }
                    sb.invalidate();
                }
            }
        };

        final double[] anglesDeg = {184.0, 159.0, 134.0, 109.0, 84.0};
        float arcRadiusDp = 110f;
        float atkCenterDp = 18f + 41f;
        int slotSize = (int) (46 * dp);

        for (int k = 0; k < SLOT_COUNT; k++) {
            final int slot = k;
            final CircleBtnView sb = new CircleBtnView(this, 10.5f);
            sb.label = String.valueOf(k + 1);
            sb.enabledSkill = false;
            skillSlots[k] = sb;

            final boolean[] longPressed = new boolean[1];
            final Runnable onLongPress = new Runnable() {
                @Override public void run() {
                    longPressed[0] = true;
                    refreshSkills.run();
                    final List<Integer> indices = new ArrayList<>();
                    final List<String> titles = new ArrayList<>();
                    for (int i = 0; i < 20; i++) {
                        int sid = lastSkillsData[i];
                        if (sid != 0) {
                            String nm = nativeGetSkillName(sid);
                            if (nm == null || nm.isEmpty()) nm = "Skill";
                            indices.add(i);
                            titles.add(nm + " (#" + sid + ")");
                        }
                    }
                    if (indices.isEmpty()) {
                        Toast.makeText(MainActivity.this,
                                "ยังไม่มีสกิลในตัวละคร (เข้าเกมและเรียนสกิลก่อน)",
                                Toast.LENGTH_SHORT).show();
                        return;
                    }
                    titles.add("ล้างช่องนี้ (ใช้ค่าเริ่มต้น)");
                    new AlertDialog.Builder(MainActivity.this)
                            .setTitle("เลือกสกิลสำหรับช่อง " + (slot + 1))
                            .setItems(titles.toArray(new String[0]), new DialogInterface.OnClickListener() {
                                @Override public void onClick(DialogInterface d, int which) {
                                    if (which < indices.size()) {
                                        int idx = indices.get(which);
                                        int sid = lastSkillsData[idx];
                                        customSkillId[slot] = sid;
                                        prefs.edit().putInt("slot_" + slot, sid).apply();
                                        nativeSelectSkill(idx);
                                    } else {
                                        customSkillId[slot] = 0;
                                        prefs.edit().remove("slot_" + slot).apply();
                                    }
                                    refreshSkills.run();
                                    hideSystemBars();
                                }
                            })
                            .setOnCancelListener(new DialogInterface.OnCancelListener() {
                                @Override public void onCancel(DialogInterface d) { hideSystemBars(); }
                            })
                            .show();
                }
            };

            sb.setOnTouchListener(new View.OnTouchListener() {
                @Override public boolean onTouch(View v, MotionEvent e) {
                    int a = e.getActionMasked();
                    if (a == MotionEvent.ACTION_DOWN) {
                        longPressed[0] = false;
                        sb.pressed = true;
                        sb.setScaleX(0.92f);
                        sb.setScaleY(0.92f);
                        sb.invalidate();
                        skH.postDelayed(onLongPress, 450);
                    } else if (a == MotionEvent.ACTION_UP) {
                        skH.removeCallbacks(onLongPress);
                        sb.pressed = false;
                        sb.setScaleX(1f);
                        sb.setScaleY(1f);
                        sb.invalidate();
                        if (!longPressed[0] && slotSkillIdx[slot] >= 0) {
                            skH.removeCallbacks(releaseSkillMode);
                            nativeSelectSkill(slotSkillIdx[slot]);
                            refreshSkills.run();
                            nativeSkillMode(true);
                            skH.postDelayed(releaseSkillMode, 300);
                        }
                    } else if (a == MotionEvent.ACTION_CANCEL) {
                        skH.removeCallbacks(onLongPress);
                        sb.pressed = false;
                        sb.setScaleX(1f);
                        sb.setScaleY(1f);
                        sb.invalidate();
                    }
                    return true;
                }
            });

            double rad = Math.toRadians(anglesDeg[k]);
            float cxFromRight = atkCenterDp - arcRadiusDp * (float) Math.cos(rad);
            float cyFromBottom = atkCenterDp + arcRadiusDp * (float) Math.sin(rad);
            FrameLayout.LayoutParams slp = new FrameLayout.LayoutParams(slotSize, slotSize, Gravity.BOTTOM | Gravity.END);
            slp.rightMargin = Math.max(0, (int) ((cxFromRight - 23f) * dp));
            slp.bottomMargin = Math.max(0, (int) ((cyFromBottom - 23f) * dp));
            root.addView(sb, slp);
        }

        // อัปเดตรายการสกิลอัตโนมัติทุก 1 วินาที
        final Runnable skillSyncLoop = new Runnable() {
            @Override public void run() {
                refreshSkills.run();
                skH.postDelayed(this, 1000);
            }
        };
        skH.postDelayed(skillSyncLoop, 1000);

        // จอยเดิน (ล่างซ้าย เหนือปุ่ม "คัดลอก log")
        JoyView joy = new JoyView(this);
        FrameLayout.LayoutParams jlp = new FrameLayout.LayoutParams((int) (150 * dp), (int) (150 * dp),
                Gravity.BOTTOM | Gravity.START);
        jlp.leftMargin = (int) (16 * dp);
        jlp.bottomMargin = (int) (60 * dp);
        root.addView(joy, jlp);

        // ปุ่มยาแดง / ยาฟ้า: วางด้านขวามือเหนือชุดปุ่มสกิล ดีไซน์วงกลมขอบทองเหมือนปุ่มโจมตี
        String[] potName = {"ยาแดง", "ยาฟ้า"};
        int[] potFill = {0x998E2424, 0x991A3B70};
        int[] potPressed = {0xDDD32F2F, 0xDD1976D2};
        int potSize = (int) (46 * dp);
        for (int k = 0; k < 2; k++) {
            final int kind = k;
            final CircleBtnView pb = new CircleBtnView(this, 10.5f);
            pb.label = potName[k];
            pb.fillColor = potFill[k];
            pb.pressedColor = potPressed[k];
            pb.borderColor = 0xFFFFCA28;
            pb.setOnTouchListener(new View.OnTouchListener() {
                @Override public boolean onTouch(View v, MotionEvent e) {
                    int a = e.getActionMasked();
                    if (a == MotionEvent.ACTION_DOWN) {
                        pb.pressed = true;
                        pb.setScaleX(0.92f);
                        pb.setScaleY(0.92f);
                        pb.invalidate();
                    } else if (a == MotionEvent.ACTION_UP) {
                        pb.pressed = false;
                        pb.setScaleX(1f);
                        pb.setScaleY(1f);
                        pb.invalidate();
                        nativePotion(kind);
                    } else if (a == MotionEvent.ACTION_CANCEL) {
                        pb.pressed = false;
                        pb.setScaleX(1f);
                        pb.setScaleY(1f);
                        pb.invalidate();
                    }
                    return true;
                }
            });
            FrameLayout.LayoutParams plp = new FrameLayout.LayoutParams(potSize, potSize, Gravity.BOTTOM | Gravity.END);
            plp.rightMargin = (int) (18 * dp);
            plp.bottomMargin = (int) ((200 + k * 52) * dp);
            root.addView(pb, plp);
        }

        // จัดพื้นที่เกมให้เป็น 4:3 กลางจอ (ภาพของเกมถูกขยายให้เต็มพื้นที่นี้)
        root.addOnLayoutChangeListener(new View.OnLayoutChangeListener() {
            @Override public void onLayoutChange(View r, int l, int t, int rt, int b,
                                                 int ol, int ot, int or, int ob) {
                int w = rt - l, h = b - t;
                if (w <= 0 || h <= 0) return;
                int vw, vh;
                if (w * 3 > h * 4) { vh = h; vw = h * 4 / 3; } else { vw = w; vh = w * 3 / 4; }
                FrameLayout.LayoutParams lp = (FrameLayout.LayoutParams) view.getLayoutParams();
                if (lp.width != vw || lp.height != vh) {
                    lp.width = vw;
                    lp.height = vh;
                    view.setLayoutParams(lp);
                }
            }
        });
        setContentView(root);
        hideSystemBars();
    }

    // ---------- นำเข้าไฟล์เกมจาก zip ----------
    private static final int PICK_ZIP = 1;
    private File muDir;
    private TextView status;
    private Button pick;

    private static boolean hasData(File mu) {
        if (new File(mu, ".importing").exists()) return false;   // นำเข้าค้างไว้ไม่ครบ
        File[] list = mu.listFiles();
        if (list != null) for (File f : list)
            if (f.isDirectory() && f.getName().equalsIgnoreCase("Data")) return true;
        return false;
    }

    private void showImport(File mu) {
        muDir = mu;
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER);
        status = new TextView(this);
        status.setText("ยังไม่มีไฟล์เกม\nเลือกไฟล์ .zip ที่มีโฟลเดอร์ Data ของ MU");
        status.setGravity(Gravity.CENTER);
        status.setTextSize(18);
        box.addView(status);
        pick = new Button(this);
        pick.setText("เลือกไฟล์ zip");
        pick.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("*/*");
                startActivityForResult(i, PICK_ZIP);
            }
        });
        box.addView(pick, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT));
        setContentView(box);
    }

    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != PICK_ZIP || result != RESULT_OK || data == null) return;
        final Uri uri = data.getData();
        pick.setEnabled(false);
        show("กำลังตรวจไฟล์...");
        new Thread(new Runnable() {
            @Override public void run() {
                try {
                    importZip(uri);
                    runOnUiThread(new Runnable() { @Override public void run() { recreate(); } });
                } catch (final Exception e) {
                    runOnUiThread(new Runnable() { @Override public void run() {
                        status.setText("นำเข้าไม่สำเร็จ: " + e.getMessage());
                        pick.setEnabled(true);
                    } });
                }
            }
        }).start();
    }

    private void show(final String text) {
        runOnUiThread(new Runnable() { @Override public void run() { status.setText(text); } });
    }

    private ZipInputStream openZip(Uri uri) throws IOException {
        return new ZipInputStream(new BufferedInputStream(getContentResolver().openInputStream(uri)),
                Charset.forName("ISO-8859-1"));
    }

    private void importZip(Uri uri) throws IOException {
        // รอบแรก: หาว่าโฟลเดอร์ Data อยู่ชั้นไหนใน zip
        String prefix = null;
        try (ZipInputStream z = openZip(uri)) {
            ZipEntry e;
            while (prefix == null && (e = z.getNextEntry()) != null) {
                String n = "/" + e.getName().replace('\\', '/');
                int i = n.toLowerCase(Locale.ROOT).indexOf("/data/");
                if (i >= 0) prefix = n.substring(1, i + 1);
            }
        }
        if (prefix == null) throw new IOException("ไม่พบโฟลเดอร์ Data ใน zip");

        File marker = new File(muDir, ".importing");
        marker.createNewFile();
        String root = muDir.getCanonicalPath() + File.separator;
        byte[] buf = new byte[65536];
        int count = 0;
        try (ZipInputStream z = openZip(uri)) {
            ZipEntry e;
            while ((e = z.getNextEntry()) != null) {
                String n = e.getName().replace('\\', '/');
                if (e.isDirectory() || !n.startsWith(prefix)) continue;
                n = n.substring(prefix.length());
                String low = n.toLowerCase(Locale.ROOT);
                if (low.endsWith(".exe") || low.endsWith(".dll")) continue;
                if (low.startsWith("data/")) n = "Data/" + n.substring(5);
                File out = new File(muDir, n);
                if (!out.getCanonicalPath().startsWith(root)) continue;
                out.getParentFile().mkdirs();
                try (FileOutputStream o = new FileOutputStream(out)) {
                    int len;
                    while ((len = z.read(buf)) > 0) o.write(buf, 0, len);
                }
                if (++count % 50 == 0) show("กำลังนำเข้า... " + count + " ไฟล์");
            }
        }
        marker.delete();
    }

    private void copyLog() {
        try {
            Process pr = Runtime.getRuntime().exec(new String[]{
                    "logcat", "-d", "-b", "main,crash", "-s", "MU:V", "libc:F", "DEBUG:F", "AndroidRuntime:E"});
            java.util.Scanner sc = new java.util.Scanner(pr.getInputStream(), "UTF-8").useDelimiter("\\A");
            String log = sc.hasNext() ? sc.next() : "";
            if (log.length() > 40000) log = log.substring(log.length() - 40000);   // เอาเฉพาะช่วงท้าย
            ((android.content.ClipboardManager) getSystemService(CLIPBOARD_SERVICE))
                    .setPrimaryClip(android.content.ClipData.newPlainText("MU log", log));
            Toast.makeText(this, "คัดลอก log เกมแล้ว", Toast.LENGTH_SHORT).show();
        } catch (Exception e) {
            Toast.makeText(this, "คัดลอกไม่ได้: " + e.getMessage(), Toast.LENGTH_LONG).show();
        }
    }

    private void hideSystemBars() {
        getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                        | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                        | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }

    @Override protected void onPause() {
        super.onPause();
        if (view != null) nativeSoundPause(true);
    }

    @Override protected void onResume() {
        super.onResume();
        if (view != null) nativeSoundPause(false);
    }

    @Override public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) hideSystemBars();
    }

    @Override public boolean dispatchKeyEvent(KeyEvent e) {
        int code = e.getKeyCode();
        if (view == null || code == KeyEvent.KEYCODE_BACK || code == KeyEvent.KEYCODE_VOLUME_UP
                || code == KeyEvent.KEYCODE_VOLUME_DOWN) {
            return super.dispatchKeyEvent(e);
        }
        sendKey(e);
        return true;
    }

    @Override public void surfaceCreated(SurfaceHolder h) { nativeSurface(h.getSurface()); }
    @Override public void surfaceChanged(SurfaceHolder h, int format, int w, int hh) {}
    @Override public void surfaceDestroyed(SurfaceHolder h) { nativeSurface(null); }
}
