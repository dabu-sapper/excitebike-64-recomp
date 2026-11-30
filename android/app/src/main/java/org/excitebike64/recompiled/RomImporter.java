package org.excitebike64.recompiled;

import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import java.io.*;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;

public final class RomImporter {
    private static final long ROM_SIZE = 16L * 1024 * 1024;
    private static final String SHA1 = "c2fac422af135409c1b38569b309f9d452c81c35";

    private RomImporter() {}

    public static Intent pickerIntent() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        return intent;
    }

    // Call on a worker thread. The returned file is a staging file, not
    // the runtime's registered ROM. Caller must hand it to the native importer.
    public static File stage(Context context, Uri uri) throws IOException {
        File temporary = File.createTempFile("excitebike-", ".z64", context.getCacheDir());
        boolean valid = false;
        try {
            MessageDigest digest = MessageDigest.getInstance("SHA-1");
            long count = 0;
            try (InputStream input = context.getContentResolver().openInputStream(uri);
                 OutputStream output = new FileOutputStream(temporary)) {
                if (input == null) throw new IOException("Cannot open selected ROM");
                byte[] buffer = new byte[65536];
                int n;
                while ((n = input.read(buffer)) != -1) {
                    count += n;
                    if (count > ROM_SIZE) throw new IOException("Incorrect ROM size");
                    digest.update(buffer, 0, n);
                    output.write(buffer, 0, n);
                }
            }
            StringBuilder hash = new StringBuilder();
            for (byte b : digest.digest()) {
                hash.append(Character.forDigit((b & 255) >>> 4, 16));
                hash.append(Character.forDigit(b & 15, 16));
            }
            if (count != ROM_SIZE || !SHA1.equals(hash.toString())) {
                throw new IOException("Expected Excitebike 64 (USA) (Rev 1), big-endian .z64");
            }
            valid = true;
            return temporary;
        } catch (NoSuchAlgorithmException e) {
            throw new IOException("SHA-1 unavailable", e);
        } finally {
            if (!valid) temporary.delete();
        }
    }
}
