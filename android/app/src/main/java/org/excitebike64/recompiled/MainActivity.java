package org.excitebike64.recompiled;

import android.os.Bundle;
import java.io.File;
import java.io.InputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import android.view.View;
import org.libsdl.app.SDLActivity;

public class MainActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "main" };
    }

    @Override
    protected void onCreate(Bundle state) {
        try {
            File storage = getExternalFilesDir(null);
            if (storage == null) throw new IOException("Android app storage unavailable");
            File marker = new File(storage, ".private-storage-migrated");
            if (!marker.exists()) {
                copyMissing(new File(getFilesDir(), "userdata"), new File(storage, "userdata"));
                // Also preserve data from older builds that used HOME or the working directory.
                File[] oldFiles = getFilesDir().listFiles();
                if (oldFiles == null) throw new IOException("Cannot list old app storage");
                for (File old : oldFiles) {
                    String name = old.getName();
                    if (!name.equals("userdata") && !name.equals("assets") &&
                            !name.equals("recompcontrollerdb.txt")) {
                        copyMissing(old, new File(storage, name));
                    }
                }
                if (!marker.createNewFile() && !marker.exists()) throw new IOException("Cannot mark migration");
            }
            for (String name : getAssets().list("")) {
                if (name.equals("assets") || name.equals("recompcontrollerdb.txt")) {
                    copyAsset(name, new File(storage, name));
                }
            }
        } catch (IOException e) {
            throw new IllegalStateException("Cannot prepare game resources", e);
        }
        super.onCreate(state);
        applyFullscreen();
    }

    @Override
    public void onWindowFocusChanged(boolean focused) {
        super.onWindowFocusChanged(focused);
        if (focused) applyFullscreen();
    }


    private static final int PICK_ROM = 6401;
    private final java.util.concurrent.Semaphore pickerDone = new java.util.concurrent.Semaphore(0);
    private final java.util.concurrent.atomic.AtomicBoolean pickerBusy = new java.util.concurrent.atomic.AtomicBoolean(false);
    private volatile String pickedPath;

    // Called from the native game thread, never the Android UI thread.
    public String pickRomFile() {
        if (android.os.Looper.myLooper() == android.os.Looper.getMainLooper() ||
                !pickerBusy.compareAndSet(false, true)) return null;
        pickedPath = null;
        pickerDone.drainPermits();
        runOnUiThread(() -> {
            try {
                android.content.Intent intent = new android.content.Intent(android.content.Intent.ACTION_OPEN_DOCUMENT);
                intent.addCategory(android.content.Intent.CATEGORY_OPENABLE);
                intent.setType("*/*");
                startActivityForResult(intent, PICK_ROM);
            } catch (RuntimeException e) {
                android.util.Log.e("EB64", "Cannot open document picker", e);
                pickerDone.release();
            }
        });
        pickerDone.acquireUninterruptibly();
        pickerBusy.set(false);
        return pickedPath;
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, android.content.Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != PICK_ROM) return;
        if (resultCode != RESULT_OK || data == null || data.getData() == null) {
            pickerDone.release();
            return;
        }
        final android.net.Uri uri = data.getData();
        new Thread(() -> {
            File destination = null;
            try {
                destination = File.createTempFile("rom-import-", ".z64", getCacheDir());
                try (InputStream input = getContentResolver().openInputStream(uri);
                     FileOutputStream output = new FileOutputStream(destination)) {
                    if (input == null) throw new IOException("Cannot read selected document");
                    byte[] buffer = new byte[65536];
                    long total = 0;
                    int count;
                    while ((count = input.read(buffer)) != -1) {
                        total += count;
                        if (total > 64L * 1024 * 1024) throw new IOException("ROM exceeds size limit");
                        output.write(buffer, 0, count);
                    }
                }
                pickedPath = destination.getAbsolutePath();
            } catch (IOException | RuntimeException e) {
                if (destination != null) destination.delete();
                android.util.Log.e("EB64", "ROM import failed", e);
            } finally {
                pickerDone.release();
            }
        }, "ROM import").start();
    }

    private void copyMissing(File source, File destination) throws IOException {
        if (!source.exists()) return;
        if (source.isDirectory()) {
            if (!destination.isDirectory() && !destination.mkdirs()) throw new IOException("Cannot create " + destination);
            File[] children = source.listFiles();
            if (children == null) throw new IOException("Cannot list " + source);
            for (File child : children) copyMissing(child, new File(destination, child.getName()));
        } else if (!destination.exists()) {
            File temporary = File.createTempFile("migration-", ".tmp", destination.getParentFile());
            try {
                java.nio.file.Files.copy(source.toPath(), temporary.toPath(), java.nio.file.StandardCopyOption.REPLACE_EXISTING);
                java.nio.file.Files.move(temporary.toPath(), destination.toPath());
            } finally {
                temporary.delete();
            }
        }
    }

    private void copyAsset(String path, File destination) throws IOException {
        String[] children = getAssets().list(path);
        if (children != null && children.length > 0) {
            if (!destination.isDirectory() && !destination.mkdirs()) {
                throw new IOException("Cannot create " + destination);
            }
            for (String child : children) {
                copyAsset(path + "/" + child, new File(destination, child));
            }
        } else {
            try (InputStream input = getAssets().open(path);
                 FileOutputStream output = new FileOutputStream(destination)) {
                byte[] buffer = new byte[65536];
                int count;
                while ((count = input.read(buffer)) != -1) {
                    output.write(buffer, 0, count);
                }
            }
        }
    }

    private void applyFullscreen() {
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY |
            View.SYSTEM_UI_FLAG_FULLSCREEN |
            View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
            View.SYSTEM_UI_FLAG_LAYOUT_STABLE |
            View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN |
            View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }
}
