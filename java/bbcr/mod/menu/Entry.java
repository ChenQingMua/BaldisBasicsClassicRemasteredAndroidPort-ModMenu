package bbcr.mod.menu;

import android.app.Activity;
import android.app.Application;
import android.os.Bundle;
import android.view.View;

public class Entry {

    private static boolean soLoaded = false;
    private static boolean callbacksRegistered = false;

    public static void start(final Activity activity) {
        if (activity == null) return;

        if (!soLoaded) {
            try {
                System.loadLibrary("ModMenu");
                soLoaded = true;
            } catch (Throwable t) {
            }
        }

        if (soLoaded) {
            try {
                Native.setLogPackage(activity.getPackageName());
            } catch (Throwable t) {
            }
        }

        try {
            JavaLog.init(activity);
        } catch (Throwable t) {
            android.util.Log.e("BBCR", "java log init failed", t);
        }

        try {
            Config.init(activity);
        } catch (Throwable t) {
            android.util.Log.e("BBCR", "config init failed", t);
        }

        registerLifecycle(activity);

        final View decorView = activity.getWindow().getDecorView();
        if (decorView != null) {
            decorView.postDelayed(new Runnable() {
                @Override
                public void run() {
                    try {
                        Menu.getInstance(activity).show();
                    } catch (Throwable t) {
                    }
                }
            }, 300);
        }
    }

    private static void registerLifecycle(final Activity activity) {
        if (callbacksRegistered) return;
        Application app = activity.getApplication();
        if (app == null) return;

        try {
            app.registerActivityLifecycleCallbacks(new Application.ActivityLifecycleCallbacks() {
                @Override
                public void onActivityCreated(Activity a, Bundle savedInstanceState) {
                }

                @Override
                public void onActivityStarted(Activity a) {
                }

                @Override
                public void onActivityResumed(Activity a) {
                    if (a != activity) return;
                    try {
                        Menu.getInstance(activity).onActivityResume(a);
                    } catch (Throwable t) {
                        android.util.Log.e("BBCR", "menu rebuild failed", t);
                    }
                }

                @Override
                public void onActivityPaused(Activity a) {
                    if (a != activity) return;
                    try {
                        Menu.getInstance(activity).onActivityPause();
                    } catch (Throwable t) {
                        android.util.Log.e("BBCR", "menu detach failed", t);
                    }
                }

                @Override
                public void onActivityStopped(Activity a) {
                }

                @Override
                public void onActivitySaveInstanceState(Activity a, Bundle outState) {
                }

                @Override
                public void onActivityDestroyed(Activity a) {
                }
            });
            callbacksRegistered = true;
        } catch (Throwable t) {
            android.util.Log.e("BBCR", "cannot register lifecycle callbacks", t);
        }
    }
}
