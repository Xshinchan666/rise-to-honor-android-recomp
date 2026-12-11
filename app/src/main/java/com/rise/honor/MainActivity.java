package com.rise.honor;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.os.Handler;
import android.os.Looper;
import android.provider.Settings;
import android.system.Os;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.FrameLayout;
import android.widget.TextView;
import android.widget.Toast;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

public class MainActivity extends Activity {
    public static final String GAME_DIR = "/storage/emulated/0/RiseToHonor";
    private static final int PICK_BIOS = 1001;
    private TextView statusText;
    private Button openSettingsBtn;
    private Button btnPlay;
    private Button btnMenu;
    private Button btnPickBios;
    private View gamePad;
    private View settingsScroll;
    private View rootLayout;
    private TextView liveText;
    private final Handler liveHandler = new Handler(Looper.getMainLooper());
    private final Runnable liveUpdater = new Runnable() {
        @Override
        public void run() {
            if (isPlaying && !booting && liveText != null) {
                try {
                    liveText.setText(nativeGetStatus());
                } catch (Throwable ignored) {
                }
                liveHandler.postDelayed(this, 500);
            }
        }
    };
    private boolean isPlaying = false;
    private boolean booted = false;
    private boolean booting = false;
    private String lastIsoPath = "";
    private String lastBiosPath = "";
    private String lastCheats = "";
    private String lastStatus = "";
    private CheckBox chkGod;
    private CheckBox chkHealth;
    private CheckBox chkChi;
    private CheckBox chkOneHit;
    private CheckBox chkUnlock;

    static {
        System.loadLibrary("ps2xruntime");
    }

    public native String nativeInit();
    public native String nativeGetStatus();
    public native void nativeButton(String code);
    public native void nativeCheat(String cheats);
    public native int[] nativeGetFrame();
    public native short[] nativeGetAudioSamples(int count);
    public native void nativeStartLoop();
    public native void nativeStopLoop();
    private GameView gameView;
    private SpuPlayer spuPlayer;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);
        statusText = findViewById(R.id.statusText);
        gamePad = findViewById(R.id.gamePad);
        settingsScroll = findViewById(R.id.settingsScroll);
        gamePad.setVisibility(View.GONE);
        settingsScroll.setVisibility(View.VISIBLE);
        gameView = new GameView(this, this);
        gameView.setVisibility(View.GONE);
        addContentView(gameView, new android.view.ViewGroup.LayoutParams(android.view.ViewGroup.LayoutParams.MATCH_PARENT, android.view.ViewGroup.LayoutParams.MATCH_PARENT));
        rootLayout = (View) settingsScroll.getParent();
        liveText = new TextView(this);
        liveText.setTextColor(0xFFFFFFFF);
        liveText.setTextSize(11);
        liveText.setBackgroundColor(0x88000000);
        liveText.setPadding(8, 8, 8, 8);
        liveText.setVisibility(View.GONE);
        FrameLayout.LayoutParams liveLp = new FrameLayout.LayoutParams(FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.WRAP_CONTENT);
        liveLp.gravity = Gravity.BOTTOM;
        addContentView(liveText, liveLp);
        spuPlayer = new SpuPlayer(this);
        openSettingsBtn = findViewById(R.id.openSettingsBtn);
        openSettingsBtn.setOnClickListener(v -> openAllFilesSettings());
        chkGod = findViewById(R.id.chkGod);
        chkHealth = findViewById(R.id.chkHealth);
        chkChi = findViewById(R.id.chkChi);
        chkOneHit = findViewById(R.id.chkOneHit);
        chkUnlock = findViewById(R.id.chkUnlock);
        loadCheats();
        View.OnClickListener cheatListener = v -> applyCheats();
        chkGod.setOnClickListener(cheatListener);
        chkHealth.setOnClickListener(cheatListener);
        chkChi.setOnClickListener(cheatListener);
        chkOneHit.setOnClickListener(cheatListener);
        chkUnlock.setOnClickListener(cheatListener);
        bindPadButton(R.id.btnUp, "UP");
        bindPadButton(R.id.btnDown, "DOWN");
        bindPadButton(R.id.btnLeft, "LEFT");
        bindPadButton(R.id.btnRight, "RIGHT");
        bindPadButton(R.id.btnTriangle, "TRIANGLE");
        bindPadButton(R.id.btnSquare, "SQUARE");
        bindPadButton(R.id.btnCircle, "CIRCLE");
        bindPadButton(R.id.btnCross, "CROSS");
        bindPadButton(R.id.btnStart, "START");
        bindPadButton(R.id.btnSelect, "SELECT");
        bindPadButton(R.id.btnL1, "L1");
        bindPadButton(R.id.btnR1, "R1");
        bindPadButton(R.id.btnL2, "L2");
        bindPadButton(R.id.btnR2, "R2");
        bindPadButton(R.id.btnL3, "L3");
        bindPadButton(R.id.btnR3, "R3");
        btnPickBios = findViewById(R.id.btnPickBios);
        if (btnPickBios != null) btnPickBios.setOnClickListener(v -> pickBios());
        btnPlay = findViewById(R.id.btnPlay);
        if (btnPlay != null) btnPlay.setOnClickListener(v -> onPlayPressed());
        btnMenu = findViewById(R.id.btnMenu);
        if (btnMenu != null) btnMenu.setOnClickListener(v -> onMenuPressed());
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R && !Environment.isExternalStorageManager()) {
            Intent i = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
            i.setData(Uri.parse("package:" + getPackageName()));
            startActivity(i);
        }
        checkStorageAndScan();
    }

    @Override
    protected void onResume() {
        super.onResume();
        checkStorageAndScan();
    }

    private void bindPadButton(int id, final String code) {
        Button b = findViewById(id);
        if (b == null) return;
        b.setOnClickListener(v -> {
            try {
                nativeButton(code);
            } catch (Throwable t) {
                Toast.makeText(this, "Tombol " + code, Toast.LENGTH_SHORT).show();
            }
        });
    }

    private void onPlayPressed() {
        if (booting) {
            Toast.makeText(this, "VM masih booting, tunggu sebentar...", Toast.LENGTH_SHORT).show();
            return;
        }
        isPlaying = true;
        Toast.makeText(this, "Memulai game...", Toast.LENGTH_SHORT).show();
        checkStorageAndScan();
    }

    private void onMenuPressed() {
        isPlaying = false;
        try { nativeStopLoop(); } catch (Throwable ignored) {}
        if (gameView != null) gameView.stop();
        if (spuPlayer != null) spuPlayer.stop();
        checkStorageAndScan();
    }

    private String cheatString() {
        StringBuilder sb = new StringBuilder();
        if (chkGod.isChecked()) sb.append("god,");
        if (chkHealth.isChecked()) sb.append("health,");
        if (chkChi.isChecked()) sb.append("chi,");
        if (chkOneHit.isChecked()) sb.append("onehit,");
        if (chkUnlock.isChecked()) sb.append("unlock,");
        return sb.toString();
    }

    private void applyCheats() {
        String cheats = cheatString();
        getSharedPreferences("rise", MODE_PRIVATE).edit()
            .putBoolean("god", chkGod.isChecked())
            .putBoolean("health", chkHealth.isChecked())
            .putBoolean("chi", chkChi.isChecked())
            .putBoolean("onehit", chkOneHit.isChecked())
            .putBoolean("unlock", chkUnlock.isChecked())
            .apply();
        try {
            Os.setenv("RISE_CHEATS", cheats, true);
            nativeCheat(cheats);
        } catch (Throwable t) {
            Toast.makeText(this, "Cheat tersimpan: " + cheats, Toast.LENGTH_SHORT).show();
        }
        if (!cheats.equals(lastCheats)) {
            booted = false;
        }
    }

    private void loadCheats() {
        android.content.SharedPreferences p = getSharedPreferences("rise", MODE_PRIVATE);
        chkGod.setChecked(p.getBoolean("god", false));
        chkHealth.setChecked(p.getBoolean("health", false));
        chkChi.setChecked(p.getBoolean("chi", false));
        chkOneHit.setChecked(p.getBoolean("onehit", false));
        chkUnlock.setChecked(p.getBoolean("unlock", false));
    }

    private void pickBios() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        startActivityForResult(intent, PICK_BIOS);
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == PICK_BIOS && resultCode == RESULT_OK && data != null && data.getData() != null) {
            Uri uri = data.getData();
            File dir = new File(GAME_DIR);
            if (!dir.exists()) dir.mkdirs();
            File dest = new File(dir, "bios.bin");
            try {
                InputStream in = getContentResolver().openInputStream(uri);
                OutputStream out = new FileOutputStream(dest);
                byte[] buf = new byte[8192];
                int len;
                while ((len = in.read(buf)) > 0) out.write(buf, 0, len);
                out.close();
                in.close();
                Toast.makeText(this, "BIOS tersimpan: " + dest.getAbsolutePath(), Toast.LENGTH_LONG).show();
                booted = false;
                checkStorageAndScan();
            } catch (Exception e) {
                Toast.makeText(this, "Gagal menyimpan BIOS: " + e.getMessage(), Toast.LENGTH_LONG).show();
            }
        }
    }

    private void openAllFilesSettings() {
        Intent intent = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, Uri.parse("package:" + getPackageName()));
        startActivity(intent);
    }

    private void applyPlayingVisibility() {
        if (isPlaying && !booting) {
            if (rootLayout != null) {
                rootLayout.setBackgroundColor(0x00000000);
                rootLayout.bringToFront();
            }
            if (liveText != null) liveText.bringToFront();
            gamePad.setVisibility(View.VISIBLE);
            settingsScroll.setVisibility(View.GONE);
            if (gameView != null) {
                gameView.setVisibility(View.VISIBLE);
                gameView.start();
            }
            if (spuPlayer != null) spuPlayer.start();
            try { nativeStartLoop(); } catch (Throwable ignored) {}
            if (liveText != null) {
                liveText.setVisibility(View.VISIBLE);
                liveHandler.removeCallbacks(liveUpdater);
                liveHandler.post(liveUpdater);
            }
        } else {
            if (rootLayout != null) rootLayout.setBackgroundColor(0xFF111111);
            gamePad.setVisibility(View.GONE);
            settingsScroll.setVisibility(View.VISIBLE);
            if (gameView != null) {
                gameView.stop();
                gameView.setVisibility(View.GONE);
            }
            if (spuPlayer != null) spuPlayer.stop();
            try { nativeStopLoop(); } catch (Throwable ignored) {}
            liveHandler.removeCallbacks(liveUpdater);
            if (liveText != null) liveText.setVisibility(View.GONE);
        }
    }

    private void copyBundledAssets() {
        File dir = new File(GAME_DIR);
        File biosDest = new File(dir, "bios.bin");
        if (!biosDest.exists()) {
            try {
                InputStream in = getAssets().open("bios.bin");
                OutputStream out = new FileOutputStream(biosDest);
                byte[] buf = new byte[4096];
                int n;
                while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
                in.close();
                out.close();
            } catch (Exception ignored) {}
        }
        File drvDir = new File(dir, "drivers");
        if (!drvDir.exists()) drvDir.mkdirs();
        File drvList = new File(dir, "drivers.txt");
        if (!drvList.exists()) {
            try {
                InputStream in = getAssets().open("drivers.txt");
                OutputStream out = new FileOutputStream(drvList);
                byte[] buf = new byte[4096];
                int n;
                while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
                in.close();
                out.close();
            } catch (Exception ignored) {}
        }
    }

    private void checkStorageAndScan() {
        try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R && !Environment.isExternalStorageManager()) {
                statusText.setText("Izin penyimpanan penuh belum aktif. Ketuk tombol di bawah untuk membuka pengaturan izin, aktifkan 'Izinkan akses ke semua file', lalu kembali ke aplikasi.");
                openSettingsBtn.setVisibility(View.VISIBLE);
                return;
            }
            openSettingsBtn.setVisibility(View.GONE);
            if (booting) {
                return;
            }
            File dir = new File(GAME_DIR);
            if (!dir.exists()) dir.mkdirs();
            File iso = null;
            File bios = null;
            File[] files = dir.listFiles();
            if (files != null) {
                for (File f : files) {
                    String n = f.getName().toLowerCase();
                    if (n.endsWith(".iso")) iso = f;
                    if (n.endsWith(".bin")) bios = f;
                }
            }
            if (iso == null || bios == null) {
                booted = false;
                isPlaying = false;
                statusText.setText("ISO: " + (iso != null ? iso.getName() : "Tidak ada") + "\nBIOS: " + (bios != null ? bios.getName() : "Tidak ada") + "\nLetakkan file .iso game dan BIOS .bin ke folder " + GAME_DIR);
                applyPlayingVisibility();
                return;
            }
            String cheats = cheatString();
            try {
                Os.setenv("RISE_ISO_PATH", iso.getAbsolutePath(), true);
                Os.setenv("RISE_BIOS_PATH", bios.getAbsolutePath(), true);
                Os.setenv("RISE_GAME_DIR", GAME_DIR, true);
                Os.setenv("RISE_CHEATS", cheats, true);
            } catch (Exception e) {
                statusText.setText("Gagal mengatur jalur game: " + e.getMessage());
                return;
            }
            StringBuilder vmInfo = new StringBuilder();
            vmInfo.append("ISO: ").append(iso.getName()).append("\nBIOS: ").append(bios.getName()).append(" ").append(bios.length()).append(" byte\n");
            boolean needBoot = !booted || !iso.getAbsolutePath().equals(lastIsoPath) || !bios.getAbsolutePath().equals(lastBiosPath) || !cheats.equals(lastCheats);
            if (needBoot) {
                startBootInBackground(iso, bios, cheats, vmInfo.toString());
            } else {
                statusText.setText(lastStatus);
                applyPlayingVisibility();
            }
        } catch (Throwable e) {
            statusText.setText("Error: " + e.toString());
        }
    }

    private void startBootInBackground(final File iso, final File bios, final String cheats, final String vmInfo) {
        booting = true;
        if (btnPlay != null) btnPlay.setEnabled(false);
        statusText.setText(vmInfo + "Menjalankan VM, tunggu sebentar...");
        applyPlayingVisibility();
        new Thread(() -> {
            String bootResult;
            try {
                bootResult = nativeInit();
            } catch (Throwable t) {
                bootResult = "Boot gagal: " + t.toString();
            }
            final String result = bootResult;
            runOnUiThread(() -> {
                booting = false;
                booted = true;
                lastIsoPath = iso.getAbsolutePath();
                lastBiosPath = bios.getAbsolutePath();
                lastCheats = cheats;
                copyBundledAssets();
                lastStatus = vmInfo + result + "\n";
                statusText.setText(lastStatus);
                if (btnPlay != null) btnPlay.setEnabled(true);
                applyPlayingVisibility();
            });
        }).start();
    }
}
