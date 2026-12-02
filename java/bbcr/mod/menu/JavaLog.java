package bbcr.mod.menu;

import android.content.Context;
import android.util.Log;

import java.io.File;
import java.io.FileWriter;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;

public class JavaLog {

    private static final String TAG = "BBCR";
    private static final String FILE_NAME = "java.log";

    private static final long MAX_BYTES = 512 * 1024;

    private static File sFile = null;
    private static final SimpleDateFormat TIME =
            new SimpleDateFormat("MM-dd HH:mm:ss.SSS", Locale.US);

    public static synchronized void init(Context context) {
        if (sFile != null || context == null) return;

        try {
            File ext = context.getExternalFilesDir(null);
            if (ext != null) {
                if (!ext.exists()) ext.mkdirs();
                if (ext.isDirectory() && ext.canWrite()) {
                    sFile = new File(ext, FILE_NAME);
                }
            }
        } catch (Throwable ignored) {
        }

        if (sFile == null) {
            try {
                File priv = context.getFilesDir();
                if (priv != null) {
                    if (!priv.exists()) priv.mkdirs();
                    if (priv.canWrite()) sFile = new File(priv, FILE_NAME);
                }
            } catch (Throwable ignored) {
            }
        }

        write("---- session start ----");
        if (sFile != null) {
            Log.i(TAG, "java log: " + sFile.getAbsolutePath());
        } else {
            Log.w(TAG, "java log: no writable directory");
        }
    }

    public static synchronized String path() {
        return sFile != null ? sFile.getAbsolutePath() : "(none)";
    }

    public static void i(String message) {
        write(message);
    }

    public static void e(String message) {
        write("ERROR: " + message);
    }

    public static void e(String message, Throwable t) {
        String detail = t == null ? "null"
                : (t.getClass().getSimpleName() + ": " + t.getMessage());
        write("ERROR: " + message + " | " + detail);
    }

    private static synchronized void write(String message) {
        Log.i(TAG, message);
        if (sFile == null) return;

        try {
            if (sFile.exists() && sFile.length() > MAX_BYTES) {
                sFile.delete();
            }
            boolean fresh = !sFile.exists();
            FileWriter w = new FileWriter(sFile, true);
            if (fresh) {
                w.write("BBCR java log\n");
            }
            w.write(TIME.format(new Date()));
            w.write("  ");
            w.write(message);
            w.write("\n");
            w.close();
        } catch (Throwable ignored) {
        }
    }
}
