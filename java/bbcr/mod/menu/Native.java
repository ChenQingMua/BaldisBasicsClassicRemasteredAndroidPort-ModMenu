package bbcr.mod.menu;

public final class Native {

    private Native() {
    }

    public static void init() {
        try {
            nInit();
        } catch (Throwable ignored) {
        }
    }

    public static boolean setFeature(String key, boolean enabled) {
        try {
            return nSetFeature(key, enabled);
        } catch (Throwable t) {
            return false;
        }
    }

    public static boolean isFeatureEnabled(String key) {
        try {
            return nIsFeatureEnabled(key);
        } catch (Throwable t) {
            return false;
        }
    }

    public static int featureHookCount(String key) {
        try {
            return nFeatureHookCount(key);
        } catch (Throwable t) {
            return 0;
        }
    }

    public static boolean isReady() {
        try {
            return nIsReady();
        } catch (Throwable t) {
            return false;
        }
    }

    public static int featureCount() {
        try {
            return nFeatureCount();
        } catch (Throwable t) {
            return 0;
        }
    }

    public static String logPath() {
        try {
            return nLogPath();
        } catch (Throwable t) {
            return "";
        }
    }

    public static boolean setAutoUseItem(boolean enabled) {
        try {
            return nSetAutoUseItem(enabled);
        } catch (Throwable t) {
            return false;
        }
    }

    public static boolean isAutoUseItem() {
        try {
            return nIsAutoUseItem();
        } catch (Throwable t) {
            return false;
        }
    }

    public static boolean setInfiniteItems(boolean enabled) {
        try {
            return nSetInfiniteItems(enabled);
        } catch (Throwable t) {
            return false;
        }
    }

    public static boolean isInfiniteItems() {
        try {
            return nIsInfiniteItems();
        } catch (Throwable t) {
            return false;
        }
    }

    public static String[] items() {
        try {
            String[] list = nItems();
            return list != null ? list : new String[0];
        } catch (Throwable t) {
            return new String[0];
        }
    }

    public static boolean giveItem(int index) {
        try {
            return nGiveItem(index);
        } catch (Throwable t) {
            return false;
        }
    }

    public static float setSpeed(float multiplier) {
        try {
            return nSetSpeed(multiplier);
        } catch (Throwable t) {
            return getSpeed();
        }
    }

    public static float getSpeed() {
        try {
            return nGetSpeed();
        } catch (Throwable t) {
            return 1.0f;
        }
    }

    public static boolean setNoclip(boolean enabled) {
        try {
            return nSetNoclip(enabled);
        } catch (Throwable t) {
            return false;
        }
    }

    public static boolean isNoclip() {
        try {
            return nIsNoclip();
        } catch (Throwable t) {
            return false;
        }
    }

    public static boolean setAntiPush(boolean enabled) {
        try {
            return nSetAntiPush(enabled);
        } catch (Throwable t) {
            return false;
        }
    }

    public static boolean isAntiPush() {
        try {
            return nIsAntiPush();
        } catch (Throwable t) {
            return false;
        }
    }

    public static void setLogPackage(String packageName) {
        try {
            nSetLogPackage(packageName);
        } catch (Throwable ignored) {
        }
    }

    public static float flyHeight() {
        try {
            return nFlyHeight();
        } catch (Throwable t) {
            return 0f;
        }
    }

    public static boolean flyAdjust(float delta) {
        try {
            return nFlyAdjust(delta);
        } catch (Throwable t) {
            return false;
        }
    }

    public static boolean flyStep(float step) {
        try {
            return nFlyStep(step);
        } catch (Throwable t) {
            return false;
        }
    }

    public static float flyGetStep() {
        try {
            return nFlyGetStep();
        } catch (Throwable t) {
            return 0.5f;
        }
    }

    public static boolean setRgbText(boolean enabled) {
        try {
            return nSetRgbText(enabled);
        } catch (Throwable t) {
            return false;
        }
    }

    public static boolean isRgbText() {
        try {
            return nIsRgbText();
        } catch (Throwable t) {
            return false;
        }
    }

    public static boolean setForceUppercase(boolean enabled) {
        try {
            return nSetForceUppercase(enabled);
        } catch (Throwable t) {
            return false;
        }
    }

    public static boolean isForceUppercase() {
        try {
            return nIsForceUppercase();
        } catch (Throwable t) {
            return false;
        }
    }

    private static native void nInit();

    private static native boolean nSetFeature(String key, boolean enabled);

    private static native boolean nIsFeatureEnabled(String key);

    private static native int nFeatureHookCount(String key);

    private static native boolean nIsReady();

    private static native int nFeatureCount();

    private static native String nLogPath();

    private static native boolean nSetAutoUseItem(boolean enabled);

    private static native boolean nIsAutoUseItem();

    private static native boolean nSetInfiniteItems(boolean enabled);

    private static native boolean nIsInfiniteItems();

    private static native String[] nItems();

    private static native boolean nGiveItem(int index);

    private static native float nSetSpeed(float multiplier);

    private static native float nGetSpeed();

    private static native boolean nSetNoclip(boolean enabled);

    private static native boolean nIsNoclip();

    private static native boolean nSetAntiPush(boolean enabled);

    private static native boolean nIsAntiPush();

    private static native float nFlyHeight();

    private static native boolean nFlyAdjust(float delta);

    private static native boolean nFlyStep(float step);

    private static native float nFlyGetStep();

    private static native boolean nSetRgbText(boolean enabled);

    private static native boolean nIsRgbText();

    private static native boolean nSetForceUppercase(boolean enabled);

    private static native boolean nIsForceUppercase();

    private static native void nSetLogPackage(String packageName);
}
