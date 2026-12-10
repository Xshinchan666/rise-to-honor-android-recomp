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
    private GameView gameView;
    private SpuPlayer spuPlayer;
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
        try {
            nativeCheat(getCheats());
        } catch (Throwable ignored) {}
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
        android.view.View.OnClickListener cheatListener = v -> applyCheats();
        chkGod.setOnClickListener(cheatListener);
        chkHealth.setOnClickListener(cheatListener);
        chkChi.setOnClickListener(cheatListener);
        chkOneHit.setOnClickListener(cheatListener);
        chkUnlock.setOnClickListener(cheatListener);
        gamePad.setVisibility(View.GONE);
        settingsScroll.setVisibility(View.VISIBLE);
        gameView = new GameView(this, this);
        gameView.setVisibility(View.GONE);
        addContentView(gameView, new android.view.ViewGroup.LayoutParams(android.view.ViewGroup.LayoutParams.MATCH_PARENT, android.view.ViewGroup.LayoutParams.MATCH_PARENT));
        gamePad.bringToFront();
        spuPlayer = new SpuPlayer(this);
        openSettingsBtn.setOnClickListener(v -> {
            if (Build.VERSION.SDK_INT >= 30) {
                if (!Environment.isExternalStorageManager()) {
                    Intent intent = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
                    intent.setData(Uri.parse("package:" + getPackageName()));
                    startActivity(intent);
                }
            }
        });
        View.OnClickListener buttonListener = v -> {
            try {
                String code = (String) v.getTag();
                if (code != null) {
                    nativeButton(code);
                    Toast.makeText(this, "Tombol: " + code, Toast.LENGTH_SHORT).show();
                }
            } catch (Throwable ignored) {}
        };
        int[] buttonIds = { R.id.btnCross, R.id.btnCircle, R.id.btnTriangle, R.id.btnSquare, R.id.btnStart, R.id.btnSelect, R.id.btnL1, R.id.btnR1, R.id.btnL2, R.id.btnR2, R.id.btnUp, R.id.btnDown, R.id.btnLeft, R.id.btnRight, R.id.btnL3, R.id.btnR3 };
        for (int id : buttonIds) {
            View btn = findViewById(id);
            if (btn != null) btn.setOnClickListener(buttonListener);
        }
        checkStorageAndScan();
    }
    @Override
    protected void onResume() {
        super.onResume();
        checkStorageAndScan();
    }
    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == PICK_BIOS && resultCode == RESULT_OK && data != null && data.getData() != null) {
            try {
                InputStream in = getContentResolver().openInputStream(data.getData());
                File dir = new File(GAME_DIR);
                dir.mkdirs();
                OutputStream out = new FileOutputStream(new File(dir, "bios.bin"));
                byte[] buf = new byte[8192];
                int len;
                while ((len = in.read(buf)) > 0) out.write(buf, 0, len);
                out.close();
                in.close();
                Toast.makeText(this, "BIOS tersimpan, memindai...", Toast.LENGTH_SHORT).show();
                checkStorageAndScan();
            } catch (Throwable e) {
                Toast.makeText(this, "Gagal menyimpan BIOS: " + e.getMessage(), Toast.LENGTH_LONG).show();
            }
        }
    }
    private void checkStorageAndScan() {
        File dir = new File(GAME_DIR);
        if (!dir.exists()) dir.mkdirs();
        File isoFile = null;
        File biosFile = null;
        File[] files = dir.listFiles();
        if (files != null) {
            for (File f : files) {
                String n = f.getName().toLowerCase();
                if (n.endsWith(".iso")) isoFile = f;
                if (n.equals("bios.bin") || n.endsWith(".bin")) biosFile = f;
            }
        }
        File biosDest = new File(dir, "bios.bin"); if (!biosDest.exists()) { try { InputStream ain = getAssets().open("bios.bin"); OutputStream aout = new FileOutputStream(biosDest); byte[] abuf = new byte[8192]; int alen; while ((alen = ain.read(abuf)) > 0) aout.write(abuf, 0, alen); aout.close(); ain.close(); } catch (Exception ignored) {} } File drvDir = new File(dir, "drivers"); if (!drvDir.exists()) drvDir.mkdirs(); try { String[] drvAssets = getAssets().list("drivers"); if (drvAssets != null) { for (String an : drvAssets) { File dd = new File(drvDir, an); if (dd.exists()) continue; InputStream din = getAssets().open("drivers/" + an); OutputStream dout = new FileOutputStream(dd); byte[] dbuf = new byte[8192]; int dlen; while ((dlen = din.read(dbuf)) > 0) dout.write(dbuf, 0, dlen); dout.close(); din.close(); } } } catch (Exception ignored) {}
        String isoPath = (isoFile == null) ? "" : isoFile.getAbsolutePath();
        String biosPath = (biosFile == null) ? "" : biosFile.getAbsolutePath();
        String message;
        if (isoFile == null || biosFile == null) {
            isPlaying = false;
            gamePad.setVisibility(View.GONE);
            if (gameView != null) { gameView.stop(); gameView.setVisibility(View.GONE); }
            if (spuPlayer != null) spuPlayer.stop();
            settingsScroll.setVisibility(View.VISIBLE);
            openSettingsBtn.setVisibility(View.VISIBLE);
            message = "Game belum siap. Periksa isi folder:\n" + GAME_DIR + "\nISO ditemukan: " + isoPath + "\nBIOS ditemukan: " + biosPath;
            if (isoFile == null) message += "\n\nSalin file ISO game ke folder tersebut.";
            if (biosFile == null) message += "\n\nBIOS tidak ditemukan.";
        } else {
            try {
                Os.setenv("RISE_ISO_PATH", isoPath, true);
                Os.setenv("RISE_BIOS_PATH", biosPath, true);
                Os.setenv("RISE_GAME_DIR", GAME_DIR, true);
                Os.setenv("RISE_CHEATS", getCheats(), true);
            } catch (Throwable ignored) {}
            String vmInfo = "";
            try {
                vmInfo = nativeInit();
            } catch (Throwable t) {
                vmInfo = "nativeInit gagal: " + t.getMessage();
            }
            if (isPlaying) {
                gamePad.setVisibility(View.VISIBLE);
                settingsScroll.setVisibility(View.GONE);
                if (gameView != null) { gameView.setVisibility(View.VISIBLE); gameView.start(); }
                if (spuPlayer != null) spuPlayer.start();
            } else {
                gamePad.setVisibility(View.GONE);
                settingsScroll.setVisibility(View.VISIBLE);
                if (gameView != null) { gameView.stop(); gameView.setVisibility(View.GONE); }
                if (spuPlayer != null) spuPlayer.stop();
            }
            openSettingsBtn.setVisibility(View.GONE);
            message = "ISO ditemukan: " + isoPath + "\nBIOS ditemukan: " + biosPath + "\n" + vmInfo;
        }
        statusText.setText(message);
    }
}
