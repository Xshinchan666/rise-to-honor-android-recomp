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
    private GameView gameView;
    private String getCheats() {
        StringBuilder sb = new StringBuilder();
        if (chkGod.isChecked()) sb.append("god,");
        if (chkHealth.isChecked()) sb.append("health,");
        if (chkChi.isChecked()) sb.append("chi,");
        if (chkOneHit.isChecked()) sb.append("onehit,");
        if (chkUnlock.isChecked()) sb.append("unlock,");
        return sb.toString();
    }
    private void applyCheats() {
        nativeCheat(getCheats());
    }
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
        View.OnClickListener cheatListener = v -> applyCheats();
        chkGod.setOnClickListener(cheatListener);
        chkHealth.setOnClickListener(cheatListener);
        chkChi.setOnClickListener(cheatListener);
        chkOneHit.setOnClickListener(cheatListener);
        chkUnlock.setOnClickListener(cheatListener);
        View.OnClickListener buttonListener = v -> {
            String code = (String) v.getTag();
            if (code != null) {
                nativeButton(code);
                Toast.makeText(this, "Tombol " + code + " ditekan", Toast.LENGTH_SHORT).show();
            }
        };
        int[] buttonIds = { R.id.btnCross, R.id.btnCircle, R.id.btnTriangle, R.id.btnSquare, R.id.btnStart, R.id.btnSelect, R.id.btnUp, R.id.btnDown, R.id.btnLeft, R.id.btnRight, R.id.btnL1, R.id.btnR1, R.id.btnL2, R.id.btnR2, R.id.btnL3, R.id.btnR3 };
        for (int id : buttonIds) {
            View btn = findViewById(id);
            if (btn != null) btn.setOnClickListener(buttonListener);
        }
        openSettingsBtn.setOnClickListener(v -> {
            Intent i = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
            i.setData(Uri.parse("package:" + getPackageName()));
            startActivity(i);
        });
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R && !Environment.isExternalStorageManager()) {
            Intent i = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
            i.setData(Uri.parse("package:" + getPackageName()));
            startActivity(i);
        }
        gameView = new GameView(this, this);
        addContentView(gameView, new android.view.ViewGroup.LayoutParams(android.view.ViewGroup.LayoutParams.MATCH_PARENT, android.view.ViewGroup.LayoutParams.MATCH_PARENT));
        gameView.setVisibility(View.GONE);
        spuPlayer = new SpuPlayer(this);
        spuPlayer.start();
        checkStorageAndScan();
    }
    @Override
    protected void onResume() {
        super.onResume();
        checkStorageAndScan();
    }
    private void checkStorageAndScan() {
        try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R && !Environment.isExternalStorageManager()) {
                statusText.setText("Beri izin Semua File, lalu tekan PAUSE");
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
                statusText.setText("ISO: " + (iso != null ? iso.getName() : "Tidak ada") + "\nBIOS: " + (bios != null ? bios.getName() : "Tidak ada"));
                gamePad.setVisibility(View.GONE);
                settingsScroll.setVisibility(View.VISIBLE);
                isPlaying = false;
                if (spuPlayer != null) spuPlayer.stop();
                try { nativeStopLoop(); } catch (Throwable ignored) {}
                if (gameView != null) gameView.stop();
                return;
            }
            StringBuilder vmInfo = new StringBuilder();
            vmInfo.append("ISO: ").append(iso.getName()).append("\nBIOS: ").append(bios.getName()).append("\n");
            if (bios.getName().toLowerCase().contains("scph-39001") && bios.length() == 4194304L) vmInfo.append("BIOS: SCPH-39001.BIN 4MB ✓\n");
            else vmInfo.append("BIOS: " + bios.getName() + " " + bios.length() + " byte (bukan SCPH-39001.BIN 4MB, fallback HLE)\n");
            Os.setenv("RISE_ISO_PATH", iso.getAbsolutePath(), true);
            Os.setenv("RISE_BIOS_PATH", bios.getAbsolutePath(), true);
            Os.setenv("RISE_GAME_DIR", GAME_DIR, true);
            Os.setenv("RISE_CHEATS", getCheats(), true);
            String bootResult = nativeInit();
            vmInfo.append(bootResult).append("\n");
            File biosDest = new File(dir, "bios.bin"); if (!biosDest.exists()) { try { java.io.InputStream in = getAssets().open("bios.bin"); java.io.OutputStream out = new FileOutputStream(biosDest); byte[] buf = new byte[4096]; int n; while ((n = in.read(buf)) > 0) out.write(buf, 0, n); in.close(); out.close(); } catch (Exception ignored) {} } File drvDir = new File(dir, "drivers"); if (!drvDir.exists()) drvDir.mkdirs(); File drvList = new File(dir, "drivers.txt"); if (!drvList.exists()) { try { java.io.InputStream in = getAssets().open("drivers.txt"); java.io.OutputStream out = new FileOutputStream(drvList); byte[] buf = new byte[4096]; int n; while ((n = in.read(buf)) > 0) out.write(buf, 0, n); in.close(); out.close(); } catch (Exception ignored) {} }
            statusText.setText(vmInfo.toString());
            if (isPlaying) {
                settingsScroll.setVisibility(View.GONE);
                gamePad.setVisibility(View.VISIBLE);
                if (gameView != null) gameView.start();
                if (spuPlayer != null) spuPlayer.start();
                try { nativeStartLoop(); } catch (Throwable ignored) {}
            } else {
                gamePad.setVisibility(View.GONE);
                settingsScroll.setVisibility(View.VISIBLE);
                if (spuPlayer != null) spuPlayer.stop();
                try { nativeStopLoop(); } catch (Throwable ignored) {}
                if (gameView != null) gameView.stop();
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
