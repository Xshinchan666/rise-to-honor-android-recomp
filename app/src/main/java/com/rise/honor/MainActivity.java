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
import android.widget.TextView;
import java.io.File;
public class MainActivity extends Activity {
    public static final String GAME_DIR = "/storage/emulated/0/RiseToHonor";
    private TextView statusText;
    private Button openSettingsBtn;
    static {
        System.loadLibrary("ps2xruntime");
    }
    public native String nativeInit();
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);
        statusText = findViewById(R.id.statusText);
        openSettingsBtn = findViewById(R.id.openSettingsBtn);
        openSettingsBtn.setOnClickListener(v -> openAllFilesSettings());
        checkStorageAndScan();
    }
    @Override
    protected void onResume() {
        super.onResume();
        checkStorageAndScan();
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
        String isoPath = "";
        String biosPath = "";
        File[] files = dir.listFiles();
        if (files != null) {
            for (File f : files) {
                String name = f.getName().toLowerCase();
                if (isoPath.isEmpty() && name.endsWith(".iso")) isoPath = f.getAbsolutePath();
                if (biosPath.isEmpty() && name.endsWith(".bin")) biosPath = f.getAbsolutePath();
            }
        }
        try {
            Os.setenv("RISE_GAME_DIR", GAME_DIR, true);
            Os.setenv("RISE_ISO_PATH", isoPath, true);
            Os.setenv("RISE_BIOS_PATH", biosPath, true);
        } catch (Exception e) {
            statusText.setText("Gagal mengatur jalur game: " + e.getMessage());
            return;
        }
        String nativeInfo = "";
        try {
            nativeInfo = nativeInit();
        } catch (Throwable t) {
            nativeInfo = "Native runtime belum jalan: " + t.getMessage();
        }
        if (isoPath.isEmpty() || biosPath.isEmpty()) {
            String missing = "";
            if (isoPath.isEmpty()) missing += "file .iso game";
            if (biosPath.isEmpty()) {
                if (!missing.isEmpty()) missing += " dan ";
                missing += "BIOS .bin";
            }
            statusText.setText("Letakkan " + missing + " ke dalam folder " + GAME_DIR + ".\nFolder sudah dibuat otomatis.\n" + nativeInfo);
        } else {
            statusText.setText("Siap main.\nISO: " + isoPath + "\nBIOS: " + biosPath + "\n" + nativeInfo);
        }
    }
}
