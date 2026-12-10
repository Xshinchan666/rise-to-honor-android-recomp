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
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);
        statusText = findViewById(R.id.statusText);
        gamePad = findViewById(R.id.gamePad);
        settingsScroll = findViewById(R.id.settingsScroll);
        gamePad.setVisibility(View.GONE);
        settingsScroll.setVisibility(View.VISIBLE);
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
        Button btnPickBios = findViewById(R.id.btnPickBios);
        btnPickBios.setOnClickListener(v -> pickBios());
        Button btnPlay = findViewById(R.id.btnPlay);
        btnPlay.setOnClickListener(v -> {
            isPlaying = true;
            checkStorageAndScan();
        });
        Button btnMenu = findViewById(R.id.btnMenu);
        btnMenu.setOnClickListener(v -> {
            isPlaying = false;
            checkStorageAndScan();
        });
        checkStorageAndScan();
    }
    @Override
    protected void onResume() {
        super.onResume();
        checkStorageAndScan();
    }
    private void bindPadButton(int id, final String code) {
        Button b = findViewById(id);
        b.setOnClickListener(v -> {
            try {
                nativeButton(code);
            } catch (Throwable t) {
                Toast.makeText(this, "Tombol " + code, Toast.LENGTH_SHORT).show();
            }
        });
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
    private void checkStorageAndScan() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            if (!Environment.isExternalStorageManager()) {
                statusText.setText("Izin penyimpanan penuh belum aktif. Ketuk tombol di bawah untuk membuka pengaturan izin, aktifkan 'Izinkan akses ke semua file', lalu kembali ke aplikasi.");
                openSettingsBtn.setVisibility(View.VISIBLE);
                openAllFilesSettings();
                return;
            }
        }
        openSettingsBtn.setVisibility(View.GONE);
        File dir = new File(GAME_DIR);
        if (!dir.exists()) {
            dir.mkdirs();
        }
        File biosDest = new File(dir, "bios.bin"); if (!biosDest.exists()) { try { InputStream ain = getAssets().open("bios.bin"); OutputStream aout = new FileOutputStream(biosDest); byte[] abuf = new byte[8192]; int alen; while ((alen = ain.read(abuf)) > 0) aout.write(abuf, 0, alen); aout.close(); ain.close(); } catch (Exception ignored) {} } File drvDir = new File(dir, "drivers"); if (!drvDir.exists()) drvDir.mkdirs(); try { String[] drvAssets = getAssets().list("drivers"); if (drvAssets != null) { for (String an : drvAssets) { File dd = new File(drvDir, an); if (dd.exists()) continue; InputStream din = getAssets().open("drivers/" + an); OutputStream dout = new FileOutputStream(dd); byte[] dbuf = new byte[8192]; int dlen; while ((dlen = din.read(dbuf)) > 0) dout.write(dbuf, 0, dlen); dout.close(); din.close(); } } } catch (Exception ignored) {} String isoPath = "";
        String biosPath = "";
        File[] files = dir.listFiles();
        if (files != null) {
            for (File f : files) {
                String name = f.getName().toLowerCase();
                if (isoPath.isEmpty() && name.endsWith(".iso")) isoPath = f.getAbsolutePath();
                if (biosPath.isEmpty() && name.endsWith(".bin")) biosPath = f.getAbsolutePath();
            }
        }
        String cheats = cheatString();
        try {
            Os.setenv("RISE_GAME_DIR", GAME_DIR, true);
            Os.setenv("RISE_ISO_PATH", isoPath, true);
            Os.setenv("RISE_BIOS_PATH", biosPath, true);
            Os.setenv("RISE_CHEATS", cheats, true);
        } catch (Exception e) {
            statusText.setText("Gagal mengatur jalur game: " + e.getMessage());
            return;
        }
        String nativeInfo = "";
        try {
            nativeInfo = nativeInit();
            nativeCheat(cheats);
        } catch (Throwable t) {
            nativeInfo = "Native runtime belum jalan: " + t.getMessage();
        }
        if (isoPath.isEmpty() || biosPath.isEmpty()) {
            isPlaying = false;
            gamePad.setVisibility(View.GONE);
            settingsScroll.setVisibility(View.VISIBLE);
            String missing = "";
            if (isoPath.isEmpty()) missing += "file .iso game";
            if (biosPath.isEmpty()) {
                if (!missing.isEmpty()) missing += " dan ";
                missing += "BIOS .bin";
            }
            statusText.setText("Letakkan " + missing + " ke dalam folder " + GAME_DIR + ".\nBIOS tidak disertakan di aplikasi, pakai BIOS dari PS2 kamu sendiri, lalu ketuk 'Pilih BIOS' untuk menyalinnya ke folder game.\nFolder sudah dibuat otomatis.\n" + nativeInfo);
        } else {
            if (isPlaying) {
                gamePad.setVisibility(View.VISIBLE);
                settingsScroll.setVisibility(View.GONE);
            } else {
                gamePad.setVisibility(View.GONE);
                settingsScroll.setVisibility(View.VISIBLE);
            }
            statusText.setText("Siap main - VERSI FINAL.\nISO: " + isoPath + "\nBIOS: " + biosPath + "\nCheat: " + cheats + "\n" + nativeInfo);
        }
    }
}
