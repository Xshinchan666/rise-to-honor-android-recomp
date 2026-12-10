package com.rise.honor;
import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.system.Os;
import android.view.View;
import android.widget.Button;
import android.widget.CheckBox;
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
    private View gamePad;
    private View settingsScroll;
    private boolean isPlaying = false;
    private CheckBox chkGod;
    private CheckBox chkHealth;
    private CheckBox chkChi;
    private CheckBox chkOneHit;
    private CheckBox chkUnlock;
    static {
        System.loadLibrary("ps2xruntime");
    }
    public native String nativeInit();
    public native void nativeButton(String code);
    public native void nativeCheat(String cheats);
    public native int[] nativeGetFrame();
    public native short[] nativeGetAudioSamples(int count);
    public native void nativeStartLoop();
    public native void nativeStopLoop();
    private SpuPlayer spuPlayer;
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);
        statusText = findViewById(R.id.statusText);
        openSettingsBtn = findViewById(R.id.openSettingsBtn);
        gamePad = findViewById(R.id.gamePad);
        settingsScroll = findViewById(R.id.settingsScroll);
        chkGod = findViewById(R.id.chkGod);
        chkHealth = findViewById(R.id.chkHealth);
        chkChi = findViewById(R.id.chkChi);
        chkOneHit = findViewById(R.id.chkOneHit);
        chkUnlock = findViewById(R.id.chkUnlock);
        openSettingsBtn.setOnClickListener(v -> {
            Intent i = new Intent(this, SettingsActivity.class);
            startActivity(i);
        });
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R && !Environment.isExternalStorageManager()) {
            Intent i = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
            i.setData(Uri.parse("package:" + getPackageName()));
            startActivity(i);
        }
        int[] buttonIds = { R.id.btnUp, R.id.btnDown, R.id.btnLeft, R.id.btnRight, R.id.btnSquare, R.id.btnTriangle, R.id.btnCross, R.id.btnCircle, R.id.btnStart, R.id.btnSelect, R.id.btnL1, R.id.btnR1, R.id.btnL2, R.id.btnR2, R.id.btnL3, R.id.btnR3 };
        String[] buttonCodes = { "UP", "DOWN", "LEFT", "RIGHT", "SQUARE", "TRIANGLE", "CROSS", "CIRCLE", "START", "SELECT", "L1", "R1", "L2", "R2", "L3", "R3" };
        for (int i = 0; i < buttonIds.length; i++) {
            final String code = buttonCodes[i];
            findViewById(buttonIds[i]).setOnClickListener(v -> {
                nativeButton(code);
            });
        }
        findViewById(R.id.btnPause).setOnClickListener(v -> {
            isPlaying = !isPlaying;
            checkStorageAndScan();
        });
        GameView gameView = findViewById(R.id.gameView);
        gameView.setFrameProvider(() -> {
            if (isPlaying) {
                return nativeGetFrame();
            }
            return null;
        });
        spuPlayer = new SpuPlayer(() -> {
            if (isPlaying) {
                return nativeGetAudioSamples(2048);
            }
            return new short[0];
        });
        spuPlayer.start();
        checkStorageAndScan();
    }
    private void checkStorageAndScan() {
        String status = "";
        File iso = null;
        File bios = null;
        try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R && !Environment.isExternalStorageManager()) {
                statusText.setText("Beri izin Semua File, lalu tekan PAUSE");
                return;
            }
            File dir = new File(GAME_DIR);
            if (!dir.exists()) dir.mkdirs();
            File[] files = dir.listFiles();
            if (files != null) {
                for (File f : files) {
                    String n = f.getName().toLowerCase();
                    if (n.endsWith(".iso")) iso = f;
                    if (n.endsWith(".bin")) bios = f;
                }
            }
            if (iso == null || bios == null) {
                StringBuilder sb = new StringBuilder();
                sb.append("ISO: ");
                if (iso != null) sb.append(iso.getName());
                else sb.append("Tidak ada");
                sb.append("\nBIOS: ");
                if (bios != null) sb.append(bios.getName());
                else sb.append("Tidak ada");
                statusText.setText(sb.toString());
                gamePad.setVisibility(View.GONE);
                settingsScroll.setVisibility(View.VISIBLE);
                isPlaying = false;
                if (spuPlayer != null) spuPlayer.stop();
                try { nativeStopLoop(); } catch (Throwable ignored) {}
                return;
            }
            StringBuilder sb = new StringBuilder();
            sb.append("ISO: ").append(iso.getName());
            sb.append("\nBIOS: ").append(bios.getName());
            statusText.setText(sb.toString());
            if (isPlaying) {
                settingsScroll.setVisibility(View.GONE);
                gamePad.setVisibility(View.VISIBLE);
                status = nativeInit();
                statusText.setText(status);
                if (spuPlayer != null) spuPlayer.start();
                try { nativeStartLoop(); } catch (Throwable ignored) {}
            } else {
                gamePad.setVisibility(View.GONE);
                settingsScroll.setVisibility(View.VISIBLE);
                if (spuPlayer != null) spuPlayer.stop();
                try { nativeStopLoop(); } catch (Throwable ignored) {}
            }
        } catch (Throwable e) {
            statusText.setText("Error: " + e.toString());
        }
    }
    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == PICK_BIOS && resultCode == RESULT_OK && data != null && data.getData() != null) {
            Uri uri = data.getData();
            try (InputStream in = getContentResolver().openInputStream(uri);
                 OutputStream out = new FileOutputStream(new File(GAME_DIR, "SCPH-39001.BIN"))) {
                byte[] buf = new byte[4096];
                int n;
                while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
                Toast.makeText(this, "BIOS tersimpan", Toast.LENGTH_SHORT).show();
                checkStorageAndScan();
            } catch (Exception e) {
                Toast.makeText(this, "Gagal salin BIOS: " + e.toString(), Toast.LENGTH_LONG).show();
            }
        }
    }
}
