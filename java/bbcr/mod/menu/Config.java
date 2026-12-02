package bbcr.mod.menu;

import android.content.Context;
import android.util.Log;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.util.HashMap;
import java.util.Map;
import java.util.Properties;

public final class Config {

    private static final String TAG = "BBCR";
    private static final String FILE_NAME = "menu.cfg";

    private static final Map<String, String> VALUES = new HashMap<>();
    private static File sFile;
    private static boolean sLoaded = false;

    private Config() {
    }

    public static synchronized void init(Context context) {
        if (sLoaded) return;
        sLoaded = true;

        sFile = pickFile(context);
        if (sFile == null) {
            Log.w(TAG, "config: no writable directory, settings will not persist");
            return;
        }

        Properties props = new Properties();
        FileInputStream in = null;
        try {
            if (sFile.exists()) {
                in = new FileInputStream(sFile);
                props.load(in);
                for (String name : props.stringPropertyNames()) {
                    VALUES.put(name, props.getProperty(name));
                }
                Log.i(TAG, "config loaded from " + sFile.getAbsolutePath() + " (" + VALUES.size() + " entries)");
            } else {
                Log.i(TAG, "config: " + sFile.getAbsolutePath() + " does not exist yet");
            }
        } catch (Throwable t) {
            Log.e(TAG, "config load failed", t);
        } finally {
            if (in != null) {
                try {
                    in.close();
                } catch (Throwable ignored) {
                }
            }
        }
    }

    private static File pickFile(Context context) {
        try {
            File ext = context.getExternalFilesDir(null);
            if (ext != null) {
                if (!ext.exists()) ext.mkdirs();
                if (ext.isDirectory() && ext.canWrite()) {
                    return new File(ext, FILE_NAME);
                }
            }
        } catch (Throwable ignored) {
        }
        try {
            File priv = context.getFilesDir();
            if (priv != null) {
                if (!priv.exists()) priv.mkdirs();
                if (priv.canWrite()) return new File(priv, FILE_NAME);
            }
        } catch (Throwable ignored) {
        }
        return null;
    }

    public static synchronized String path() {
        return sFile != null ? sFile.getAbsolutePath() : "(none)";
    }

    public static synchronized boolean getBool(String key, boolean fallback) {
        String v = VALUES.get(key);
        if (v == null) return fallback;
        return "true".equalsIgnoreCase(v) || "1".equals(v);
    }

    public static synchronized float getFloat(String key, float fallback) {
        String v = VALUES.get(key);
        if (v == null) return fallback;
        try {
            return Float.parseFloat(v);
        } catch (Throwable t) {
            return fallback;
        }
    }

    public static synchronized int getInt(String key, int fallback) {
        String v = VALUES.get(key);
        if (v == null) return fallback;
        try {
            return Integer.parseInt(v);
        } catch (Throwable t) {
            return fallback;
        }
    }

    public static synchronized void setBool(String key, boolean value) {
        VALUES.put(key, value ? "true" : "false");
    }

    public static synchronized void setFloat(String key, float value) {
        VALUES.put(key, String.valueOf(value));
    }

    public static synchronized void setInt(String key, int value) {
        VALUES.put(key, String.valueOf(value));
    }

    public static synchronized void save() {
        if (sFile == null) return;

        Properties props = new Properties();
        for (Map.Entry<String, String> e : VALUES.entrySet()) {
            props.setProperty(e.getKey(), e.getValue());
        }

        FileOutputStream out = null;
        try {
            File dir = sFile.getParentFile();
            if (dir != null && !dir.exists()) dir.mkdirs();
            out = new FileOutputStream(sFile);
            props.store(out, "BBCR-ModMenu");
            Log.i(TAG, "config saved to " + sFile.getAbsolutePath() + " (" + VALUES.size() + " entries)");
        } catch (Throwable t) {
            Log.e(TAG, "config save failed", t);
        } finally {
            if (out != null) {
                try {
                    out.close();
                } catch (Throwable ignored) {
                }
            }
        }
    }
}
