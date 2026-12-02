package bbcr.mod.menu;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.res.AssetManager;
import android.net.Uri;
import android.os.Process;
import android.widget.Toast;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;

public class Tool {

    public static void onMainButtonClicked(final Activity activity, String buttonName) {
        switch (buttonName) {
            case "Unlock all Fun Settings and Null Style":
                showUnlockDialog(activity);
                break;

            case "About":
                showAboutDialog(activity);
                break;

            case "Join Us":
                showJoinUsDialog(activity);
                break;

            default:
                Toast.makeText(activity, "Unknown button: " + buttonName, Toast.LENGTH_SHORT).show();
                break;
        }
    }

    private static AlertDialog showLocked(AlertDialog dialog) {
        dialog.setCanceledOnTouchOutside(false);
        dialog.setCancelable(false);
        dialog.show();
        return dialog;
    }

    private static void showUnlockDialog(final Activity activity) {
        if (activity == null || activity.isFinishing()) return;

        AlertDialog.Builder builder = new AlertDialog.Builder(activity);
        builder.setTitle("Unlock all Fun Settings and Null Style");

        String message = "Do you want to unlock all settings?\nThis will overwrite your current save and restart the game.\n\nPlease use this feature before entering the main menu, it may not work on some devices.";
        builder.setMessage(message);

        builder.setNegativeButton("No", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface dialog, int which) {
                dialog.dismiss();
            }
        });

        builder.setPositiveButton("Yes", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface dialog, int which) {
                dialog.dismiss();
                doUnlockAndRestart(activity);
            }
        });

        showLocked(builder.create());
    }

    private static void doUnlockAndRestart(final Activity activity) {
        File filesDir = activity.getExternalFilesDir(null);
        if (filesDir == null) {
            Toast.makeText(activity, "Failed to get game data directory", Toast.LENGTH_SHORT).show();
            return;
        }

        File targetFile = new File(filesDir, "PlayerFile_!UnassignedFile.sav");

        InputStream is = null;
        FileOutputStream fos = null;
        try {
            AssetManager am = activity.getAssets();
            is = am.open("unlock.sav");
            fos = new FileOutputStream(targetFile);

            byte[] buffer = new byte[8192];
            int length;
            while ((length = is.read(buffer)) > 0) {
                fos.write(buffer, 0, length);
            }
            fos.flush();

            Toast.makeText(activity, "Unlock successful, restarting game...", Toast.LENGTH_SHORT).show();
            restartAppDirect(activity);
        } catch (Exception e) {
            Toast.makeText(activity, "Unlock failed: " + e.getMessage(), Toast.LENGTH_LONG).show();
        } finally {
            try {
                if (is != null) is.close();
            } catch (Exception ignored) {
            }
            try {
                if (fos != null) fos.close();
            } catch (Exception ignored) {
            }
        }
    }

    private static void restartAppDirect(Activity activity) {
        try {
            Intent intent = activity.getPackageManager()
                    .getLaunchIntentForPackage(activity.getPackageName());
            if (intent != null) {
                intent.addFlags(Intent.FLAG_ACTIVITY_CLEAR_TOP
                        | Intent.FLAG_ACTIVITY_NEW_TASK
                        | Intent.FLAG_ACTIVITY_CLEAR_TASK);
                activity.startActivity(intent);
            }
            Process.killProcess(Process.myPid());
            System.exit(0);
        } catch (Throwable ignored) {
        }
    }

    private static void showAboutDialog(final Activity activity) {
        if (activity == null || activity.isFinishing()) return;

        AlertDialog.Builder builder = new AlertDialog.Builder(activity);
        builder.setTitle("About");

        String aboutText = "This is a Baldi's Basics Classic Remastered Android Port mod menu created based on And64InlineHook, thank you for playing!\n\n" +
                "You can check our source code on GitHub, link: https://github.com/ChenQingMua/BaldisBasicsClassicRemasteredAndroidPort-ModMenu\n\n" +
                "Itch@chenqingmua\n" +
                "BiliBili@3690972900755670\n" +
                "KuaiShou@JisGreen\n" +
                "YouTube@QingMuaChen";

        builder.setMessage(aboutText);

        builder.setNegativeButton("Website", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface dialog, int which) {
                dialog.dismiss();
                openUrl(activity, "https://baldi.muah.top");
            }
        });

        builder.setPositiveButton("Close", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface dialog, int which) {
                dialog.dismiss();
            }
        });

        showLocked(builder.create());
    }

    private static void showJoinUsDialog(final Activity activity) {
        if (activity == null || activity.isFinishing()) return;

        AlertDialog.Builder builder = new AlertDialog.Builder(activity);
        builder.setTitle("Join Us");
        builder.setMessage("Do you want to continue?");

        builder.setNegativeButton("No", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface dialog, int which) {
                dialog.dismiss();
            }
        });

        builder.setPositiveButton("Yes", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface dialog, int which) {
                dialog.dismiss();
                openUrl(activity, "https://qm.qq.com/q/Jr5792w5Ws");
            }
        });

        showLocked(builder.create());
    }

    private static final String[] SAVE_FILES = {
            "PlayerFile_!UnassignedFile.sav",
            "PlayerConfig_!UnassignedFile.cfg",
            "HighScores.hgh",
    };

    public static final int REQUEST_EXPORT_SAVE = 0x5A01;
    public static final int REQUEST_IMPORT_SAVE = 0x5A02;

    private static Activity sHostActivity = null;
    private static int sPendingRequest = 0;

    private static File saveDir(Activity activity) {
        File ext = null;
        try {
            ext = activity.getExternalFilesDir(null);
        } catch (Throwable ignored) {
        }
        if (ext == null) ext = activity.getFilesDir();
        return ext;
    }

    public static void exportSaveData(final Activity activity) {
        if (activity == null || activity.isFinishing()) return;
        final Activity host = activity;

        AlertDialog.Builder builder = new AlertDialog.Builder(activity);
        builder.setTitle("Export Save Data");
        builder.setMessage("Do you want to continue?\n\n"
                + "The exported file contains your settings, game progress and endless mode records.");

        builder.setNegativeButton("No", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface d, int which) {
                d.dismiss();
            }
        });

        builder.setPositiveButton("Yes", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface d, int which) {
                d.dismiss();
                launchPicker(host, REQUEST_EXPORT_SAVE);
            }
        });

        showLocked(builder.create());
    }

    public static void importSaveData(final Activity activity) {
        if (activity == null || activity.isFinishing()) return;
        final Activity host = activity;

        AlertDialog.Builder builder = new AlertDialog.Builder(activity);
        builder.setTitle("Import Save Data");
        builder.setMessage("Do you want to continue?\n\n"
                + "The following files will be overwritten:\n"
                + "PlayerFile_!UnassignedFile.sav\n"
                + "PlayerConfig_!UnassignedFile.cfg\n"
                + "HighScores.hgh\n\n"
                + "The game will restart automatically after a successful import.");

        builder.setNegativeButton("No", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface d, int which) {
                d.dismiss();
            }
        });

        builder.setPositiveButton("Yes", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface d, int which) {
                d.dismiss();
                launchPicker(host, REQUEST_IMPORT_SAVE);
            }
        });

        showLocked(builder.create());
    }

    private static void launchPicker(Activity activity, int request) {
        if (activity == null) return;
        sHostActivity = activity;
        sPendingRequest = request;

        try {
            Intent intent = new Intent();
            intent.setClassName(activity, "bbcr.mod.menu.ProxyActivity");
            intent.putExtra(ProxyActivity.EXTRA_REQUEST, request);
            if (request == REQUEST_EXPORT_SAVE) {
                intent.putExtra(ProxyActivity.EXTRA_TITLE, exportFileName());
            }
            JavaLog.i("launchPicker: starting ProxyActivity, request=" + request);
            activity.startActivity(intent);
        } catch (Throwable t) {
            JavaLog.e("launchPicker failed", t);
            showMessage(activity, "Error",
                    "Cannot open the file picker.\n\n"
                            + "Make sure ProxyActivity is declared in AndroidManifest.xml.\n\n"
                            + (t.getMessage() != null ? t.getMessage() : t.toString()));
        }
    }

    private static String exportFileName() {
        return "bbcr_" + new java.text.SimpleDateFormat("yyyyMMdd_HHmmss", java.util.Locale.US)
                .format(new java.util.Date()) + ".zip";
    }

    public static void onPickerResult(int request, Activity proxy, final Uri uri) {
        final Activity host = sHostActivity;
        if (host == null) return;

        if (request == REQUEST_EXPORT_SAVE) {
            doExport(host, proxy, uri);
        } else if (request == REQUEST_IMPORT_SAVE) {
            doImport(host, proxy, uri);
        }
    }

    public static void onPickerCancelled(int request) {
        sPendingRequest = 0;
    }

    public static void onPickerFailed(int request, final String message) {
        final Activity host = sHostActivity;
        if (host == null) return;
        host.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                showMessage(host, "Error", "Cannot open the file picker.\n\n" + message);
            }
        });
    }

    private static void doExport(final Activity host, Activity proxy, final Uri target) {
        final android.content.ContentResolver resolver = proxy.getContentResolver();
        final File dir = saveDir(host);
        JavaLog.i("export: start, uri=" + target);
        JavaLog.i("export: dir=" + (dir != null ? dir.getAbsolutePath() : "null"));

        new Thread(new Runnable() {
            @Override
            public void run() {
                String error = null;
                int packed = 0;
                long zipSize = -1;
                String localCopyPath = null;
                File temp = null;
                try {
                    if (dir == null) throw new Exception("save directory unavailable");

                    final java.util.ArrayList<File> sources = new java.util.ArrayList<File>();
                    for (String entryName : SAVE_FILES) {
                        File f = new File(dir, entryName);
                        boolean ok = f.exists() && f.isFile() && f.length() > 0;
                        JavaLog.i("export: " + entryName
                                + " exists=" + f.exists() + " size=" + f.length()
                                + (ok ? " -> include" : " -> skip"));
                        if (ok) sources.add(f);
                    }
                    if (sources.isEmpty()) {
                        throw new Exception("no save file found in\n" + dir.getAbsolutePath());
                    }

                    temp = File.createTempFile("bbcr_export_", ".zip", host.getCacheDir());
                    FileOutputStream fos = new FileOutputStream(temp);
                    java.util.zip.ZipOutputStream zip = new java.util.zip.ZipOutputStream(fos);
                    byte[] buf = new byte[8192];
                    for (File f : sources) {
                        zip.putNextEntry(new java.util.zip.ZipEntry(f.getName()));
                        java.io.FileInputStream in = new java.io.FileInputStream(f);
                        int n;
                        while ((n = in.read(buf)) > 0) zip.write(buf, 0, n);
                        in.close();
                        zip.closeEntry();
                        ++packed;
                    }
                    zip.finish();
                    zip.close();
                    fos.close();
                    zipSize = temp.length();
                    JavaLog.i("export: built zip " + zipSize + " bytes, " + packed + " entries");

                    if (zipSize <= 0) throw new Exception("generated zip is empty");

                    File local = new File(dir, exportFileName());
                    java.io.FileInputStream in = new java.io.FileInputStream(temp);
                    FileOutputStream outLocal = new FileOutputStream(local);
                    int n;
                    while ((n = in.read(buf)) > 0) outLocal.write(buf, 0, n);
                    outLocal.flush();
                    outLocal.close();
                    in.close();
                    localCopyPath = local.getAbsolutePath();

                    java.io.OutputStream out = resolver.openOutputStream(target, "wt");
                    if (out == null) throw new Exception("cannot open target for writing");
                    java.io.FileInputStream tin = new java.io.FileInputStream(temp);
                    long copied = 0;
                    while ((n = tin.read(buf)) > 0) {
                        out.write(buf, 0, n);
                        copied += n;
                    }
                    out.flush();
                    out.close();
                    tin.close();

                    JavaLog.i("export: copied " + copied + " bytes to " + target);
                    if (copied != zipSize) {
                        throw new Exception("copied " + copied + " bytes, expected " + zipSize);
                    }
                } catch (Throwable t) {
                    JavaLog.e("export failed", t);
                    error = t.getMessage() != null ? t.getMessage() : t.toString();
                } finally {
                    if (temp != null) {
                        try {
                            temp.delete();
                        } catch (Throwable ignored) {
                        }
                    }
                }

                final int count = packed;
                final long size = zipSize;
                final String local = localCopyPath;
                final String fail = error;
                host.runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        if (fail == null) {
                            showMessage(host, "Export Successful",
                                    "Exported " + count + " file(s)\n"
                                            + "Zip size: " + size + " bytes\n\n"
                                            + "A copy was also saved to:\n" + local);
                        } else {
                            showMessage(host, "Export Failed", fail);
                        }
                    }
                });
            }
        }).start();
    }

    private static void doImport(final Activity host, Activity proxy, final Uri source) {
        final android.content.ContentResolver resolver = proxy.getContentResolver();
        final File dir = saveDir(host);
        JavaLog.i("import: start, uri=" + source);
        JavaLog.i("import: dir=" + (dir != null ? dir.getAbsolutePath() : "null"));

        new Thread(new Runnable() {
            @Override
            public void run() {
                String error = null;
                int restored = 0;
                try {
                    if (dir == null) throw new Exception("save directory unavailable");

                    java.io.InputStream in = resolver.openInputStream(source);
                    if (in == null) throw new Exception("cannot open source for reading");

                    java.util.zip.ZipInputStream zip = new java.util.zip.ZipInputStream(in);
                    java.util.zip.ZipEntry entry;
                    byte[] buf = new byte[8192];
                    while ((entry = zip.getNextEntry()) != null) {
                        String name = entry.getName();
                        int slash = name.lastIndexOf('/');
                        if (slash >= 0) name = name.substring(slash + 1);
                        boolean wanted = false;
                        for (String s : SAVE_FILES) {
                            if (s.equals(name)) {
                                wanted = true;
                                break;
                            }
                        }
                        if (wanted) {
                            File outFile = new File(dir, name);
                            FileOutputStream fos = new FileOutputStream(outFile);
                            int n;
                            while ((n = zip.read(buf)) > 0) fos.write(buf, 0, n);
                            fos.close();
                            ++restored;
                        }
                        zip.closeEntry();
                    }
                    zip.close();
                    in.close();
                } catch (Throwable t) {
                    JavaLog.e("import failed", t);
                    error = t.getMessage() != null ? t.getMessage() : t.toString();
                }

                JavaLog.i("import: restored " + restored + " file(s)"
                        + (error != null ? ", error=" + error : ""));

                final int count = restored;
                final String fail = error;
                host.runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        if (fail != null) {
                            showMessage(host, "Import Failed", fail);
                        } else if (count == 0) {
                            showMessage(host, "Import Failed",
                                    "No save file found in the archive.\n\n"
                                            + "Expected: PlayerFile_!UnassignedFile.sav, "
                                            + "PlayerConfig_!UnassignedFile.cfg, HighScores.hgh");
                        } else {
                            Toast.makeText(host, "Imported " + count + " file(s), restarting...",
                                    Toast.LENGTH_LONG).show();
                            restartAppDirect(host);
                        }
                    }
                });
            }
        }).start();
    }

    private static void showMessage(Activity activity, String title, String message) {
        try {
            AlertDialog.Builder builder = new AlertDialog.Builder(activity);
            builder.setTitle(title);
            builder.setMessage(message);
            builder.setPositiveButton("OK", null);
            showLocked(builder.create());
        } catch (Throwable t) {
            Toast.makeText(activity, title, Toast.LENGTH_LONG).show();
        }
    }

    private static void openUrl(Activity activity, String url) {
        try {
            Intent intent = new Intent(Intent.ACTION_VIEW, Uri.parse(url));
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            activity.startActivity(intent);
        } catch (Exception e) {
            Toast.makeText(activity, "Unable to open link", Toast.LENGTH_SHORT).show();
        }
    }
}
