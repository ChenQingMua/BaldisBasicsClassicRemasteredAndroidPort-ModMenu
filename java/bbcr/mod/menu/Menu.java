package bbcr.mod.menu;

import android.app.Activity;
import android.content.Context;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.util.Log;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.Spinner;
import android.widget.TextView;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

public class Menu {

    private static Menu instance;

    private Context context;
    private WindowManager windowManager;
    private Activity hostActivity;
    private boolean visible = false;
    
    private boolean areSubMenusHidden = false;
    private boolean pendingRestore = false;

    private List<View> menuViews = new ArrayList<View>();
    private List<WindowManager.LayoutParams> menuParamsList = new ArrayList<WindowManager.LayoutParams>();

    private static final String SENSOR_TAG = "BBCR";
    private static final float SCALE = 0.8f;
    private static final float BASE_WIDTH_DP = 160f;
    private static final float BASE_TITLE_HEIGHT_DP = 40f;
    private static final float PANEL_MARGIN_DP = 4f;

    private static final int COLOR_BG_PANEL = Color.parseColor("#AAEAEAEA"); 
    private static final int COLOR_TEXT_BLACK = Color.BLACK;                 
    private static final int COLOR_TITLE_TEXT = Color.parseColor("#FF0600FF"); 

    public static Menu getInstance(Activity activity) {
        if (instance == null) {
            instance = new Menu(activity);
        } else {
            instance.hostActivity = activity;
        }
        return instance;
    }

    private Menu(Activity activity) {
        this.hostActivity = activity;
        this.context = activity.getApplicationContext();
        this.windowManager = activity.getWindowManager();
    }

    private WindowManager windowManagerFor(Activity activity) {
        if (activity != null) {
            try {
                WindowManager wm = activity.getWindowManager();
                if (wm != null) return wm;
            } catch (Throwable ignored) {
            }
        }
        try {
            WindowManager wm =
                    (WindowManager) context.getSystemService(Context.WINDOW_SERVICE);
            if (wm != null) return wm;
        } catch (Throwable ignored) {
        }
        return null;
    }

    public void show() {
        if (visible) return;
        this.windowManager = windowManagerFor(hostActivity);

        cleanup();
        areSubMenusHidden = false;

        int panelWidthPx = dp(BASE_WIDTH_DP * SCALE);
        int marginPx = dp(PANEL_MARGIN_DP);
        int stride = panelWidthPx + marginPx;

        createMenuWindow("Main", buildMainContent(), 0, 0);
        createMenuWindow("Misc", buildItemContent(), stride, 0);
        createMenuWindow("Movement", buildMovementContent(), stride * 2, 0);
        createMenuWindow("Player", buildPlayerContent(), stride * 3, 0);

        Log.i(SENSOR_TAG, "show(): created " + menuViews.size() + " panel(s)");
        visible = true;
        applySavedConfig();
    }

    public void hide() {
        if (!visible) return;
        cleanup();
        visible = false;
    }

    public void toggle() {
        if (visible) {
            hide();
        } else {
            show();
        }
    }

    public boolean isVisible() {
        return visible;
    }

    public void onActivityPause() {
        Log.i(SENSOR_TAG, "onActivityPause: visible=" + visible + " views=" + menuViews.size());
        if (!visible) return;
        try {
            saveWindowPositions();
            Config.save();

            for (int i = 0; i < menuViews.size(); i++) {
                try {
                    View v = menuViews.get(i);
                    if (v.getParent() != null) windowManager.removeViewImmediate(v);
                } catch (Throwable ignored) {
                }
            }
            pendingRestore = true;
            Log.i(SENSOR_TAG, "menu detached on pause, config saved");
        } catch (Throwable t) {
            Log.e(SENSOR_TAG, "menu detach failed", t);
        }
    }

    private void saveWindowPositions() {
        String[] names = {"main", "misc", "movement", "player"};
        for (int i = 0; i < menuParamsList.size() && i < names.length; i++) {
            WindowManager.LayoutParams p = menuParamsList.get(i);
            Config.setInt("window." + names[i] + ".x", p.x);
            Config.setInt("window." + names[i] + ".y", p.y);
        }
    }

    private void detachViewsOnly() {
        if (windowManager != null) {
            for (int i = 0; i < menuViews.size(); i++) {
                try {
                    View v = menuViews.get(i);
                    if (v.getParent() != null) {
                        windowManager.removeViewImmediate(v);
                    }
                } catch (Throwable ignored) {
                }
            }
        }
    }

    public void onActivityResume(final Activity activity) {
        if (activity == null) return;

        this.windowManager = windowManagerFor(activity);
        if (!pendingRestore) return;
        pendingRestore = false;

        final Activity host = activity;
        android.view.View decor = activity.getWindow() != null ? activity.getWindow().getDecorView() : null;
        if (decor != null) {
            decor.postDelayed(new Runnable() {
                @Override
                public void run() {
                    try {
                        cleanup();
                        visible = false;
                        show();
                        Log.i(SENSOR_TAG, "menu rebuilt on resume from config");
                    } catch (Throwable t) {
                        Log.e(SENSOR_TAG, "menu rebuild failed", t);
                    }
                }
            }, 200);
        } else {
            try {
                cleanup();
                visible = false;
                show();
                Log.i(SENSOR_TAG, "menu rebuilt on resume from config");
            } catch (Throwable t) {
                Log.e(SENSOR_TAG, "menu rebuild failed", t);
            }
        }
    }

    private void cleanup() {
        if (windowManager != null) {
            for (int i = 0; i < menuViews.size(); i++) {
                try {
                    View v = menuViews.get(i);
                    if (v.getParent() != null) {
                        windowManager.removeView(v);
                    }
                } catch (Exception ignored) {}
            }
        }
        menuViews.clear();
        menuParamsList.clear();
    }

    private int resolveWindowType() {
        return WindowManager.LayoutParams.TYPE_APPLICATION;
    }

    private void createMenuWindow(String titleText, LinearLayout content, int offsetX, int offsetY) {
        final View menuView = createMenuView(titleText, content);
        menuViews.add(menuView);

        WindowManager.LayoutParams params = new WindowManager.LayoutParams();
        params.type = resolveWindowType();
        params.format = PixelFormat.TRANSLUCENT;
        params.flags = WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                | WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL;
        params.gravity = Gravity.TOP | Gravity.START;
        
        params.width = dp(BASE_WIDTH_DP * SCALE);
        params.height = WindowManager.LayoutParams.WRAP_CONTENT;
        params.x = offsetX;
        params.y = offsetY;
        menuParamsList.add(params);

        try {
            windowManager.addView(menuView, params);
            android.util.Log.i("BBCR", "menu window added: " + titleText + " x=" + params.x + " y=" + params.y);
        } catch (Throwable t) {
            android.util.Log.e("BBCR", "menu window FAILED: " + titleText, t);
        }
    }

    private static String configNameFor(int index) {
        switch (index) {
            case 0: return "main";
            case 1: return "misc";
            case 2: return "movement";
            case 3: return "player";
            default: return null;
        }
    }

    private View createMenuView(final String titleText, final LinearLayout content) {
        final LinearLayout container = new LinearLayout(context);
        container.setOrientation(LinearLayout.VERTICAL);
        container.setLayoutParams(new ViewGroup.LayoutParams(dp(BASE_WIDTH_DP * SCALE), ViewGroup.LayoutParams.WRAP_CONTENT));

        GradientDrawable bg = new GradientDrawable();
        bg.setColor(COLOR_BG_PANEL); 
        bg.setCornerRadius(dp(6 * SCALE));
        container.setBackgroundDrawable(bg);

        final TextView title = new TextView(context);
        title.setText(titleText);
        title.setGravity(Gravity.CENTER);
        title.setTextColor(COLOR_TITLE_TEXT); 
        title.setTextSize(TypedValue.COMPLEX_UNIT_PX, sp(20 * SCALE));
        title.setTypeface(Typeface.DEFAULT_BOLD);
        title.setLayoutParams(new LinearLayout.LayoutParams(dp(BASE_WIDTH_DP * SCALE), dp(BASE_TITLE_HEIGHT_DP * SCALE)));

        GradientDrawable titleBg = new GradientDrawable();
        titleBg.setColor(Color.WHITE); 
        titleBg.setCornerRadii(new float[]{
                dp(6 * SCALE), dp(6 * SCALE),
                dp(6 * SCALE), dp(6 * SCALE),
                dp(6 * SCALE), dp(6 * SCALE),
                dp(6 * SCALE), dp(6 * SCALE)
        });
        title.setBackgroundDrawable(titleBg);
        container.addView(title);

        final ScrollView scrollView = new ScrollView(context);
        scrollView.setLayoutParams(new LinearLayout.LayoutParams(dp(BASE_WIDTH_DP * SCALE), ViewGroup.LayoutParams.WRAP_CONTENT));
        scrollView.setVisibility(View.GONE);
        scrollView.addView(content);
        container.addView(scrollView);

        title.setOnTouchListener(new View.OnTouchListener() {
            private float lastX;
            private float lastY;
            private int paramX;
            private int paramY;

            @Override
            public boolean onTouch(View v, MotionEvent event) {
                final int windowIndex = menuViews.indexOf(container);
                if (windowIndex < 0) return false;
                final WindowManager.LayoutParams params = menuParamsList.get(windowIndex);

                switch (event.getAction()) {
                    case MotionEvent.ACTION_DOWN:
                        lastX = event.getRawX();
                        lastY = event.getRawY();
                        paramX = params.x;
                        paramY = params.y;
                        return true;
                    case MotionEvent.ACTION_MOVE:
                        params.x = paramX + (int) (event.getRawX() - lastX);
                        params.y = paramY + (int) (event.getRawY() - lastY);
                        if (windowManager != null) {
                            windowManager.updateViewLayout(container, params);
                        }
                        return true;
                    case MotionEvent.ACTION_UP:
                        float moveX = Math.abs(event.getRawX() - lastX);
                        float moveY = Math.abs(event.getRawY() - lastY);
                        if (moveX < 10 && moveY < 10) {
                            boolean isExpanded = scrollView.getVisibility() == View.VISIBLE;
                            if (isExpanded) {
                                scrollView.setVisibility(View.GONE);
                                GradientDrawable c = new GradientDrawable();
                                c.setColor(Color.WHITE);
                                c.setCornerRadii(new float[]{
                                    dp(6 * SCALE), dp(6 * SCALE), 
                                    dp(6 * SCALE), dp(6 * SCALE),
                                    dp(6 * SCALE), dp(6 * SCALE), 
                                    dp(6 * SCALE), dp(6 * SCALE)
                                });
                                title.setBackgroundDrawable(c);
                            } else {
                                scrollView.setVisibility(View.VISIBLE);
                                GradientDrawable e = new GradientDrawable();
                                e.setColor(Color.WHITE);
                                e.setCornerRadii(new float[]{
                                    dp(6 * SCALE), dp(6 * SCALE), 
                                    dp(6 * SCALE), dp(6 * SCALE),
                                    0, 0, 0, 0
                                });
                                title.setBackgroundDrawable(e);
                            }
                        }
                        return true;
                }
                return false;
            }
        });

        return container;
    }

    private LinearLayout newContentLayout() {
        LinearLayout content = new LinearLayout(context);
        content.setOrientation(LinearLayout.VERTICAL);
        content.setLayoutParams(new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT));
        return content;
    }

    private TextView buildSectionTitle(String text) {
        TextView tv = new TextView(context);
        tv.setText(text);
        tv.setGravity(Gravity.CENTER);
        tv.setTextSize(TypedValue.COMPLEX_UNIT_PX, sp(16 * SCALE));
        tv.setTextColor(COLOR_TEXT_BLACK); 
        tv.setLayoutParams(new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                dp(30 * SCALE)));
        return tv;
    }

    private CheckBox buildCheckBox(String text, android.widget.CompoundButton.OnCheckedChangeListener listener) {
        return buildCheckBox(text, null, listener);
    }

    private CheckBox buildCheckBox(String text, final String configKey,
                                   android.widget.CompoundButton.OnCheckedChangeListener listener) {
        CheckBox cb = new CheckBox(context);
        cb.setText(text);
        cb.setTextSize(TypedValue.COMPLEX_UNIT_PX, sp(14 * SCALE));
        cb.setTextColor(COLOR_TEXT_BLACK);
        cb.setClickable(true);
        cb.setFocusable(true);
        cb.setLayoutParams(new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT));

        if (configKey != null) {
            cb.setChecked(Config.getBool(configKey, false));
            cb.setOnCheckedChangeListener(new android.widget.CompoundButton.OnCheckedChangeListener() {
                @Override
                public void onCheckedChanged(android.widget.CompoundButton buttonView, boolean isChecked) {
                    Config.setBool(configKey, isChecked);
                    Config.save();
                    if (listener != null) listener.onCheckedChanged(buttonView, isChecked);
                }
            });
        } else if (listener != null) {
            cb.setOnCheckedChangeListener(listener);
        }

        return cb;
    }

    private void applySavedConfig() {
        Log.i(SENSOR_TAG, "config: " + Config.path());

        String[] features = {
                "ignore_baldi", "ignore_null", "ignore_crafters",
                "ignore_principal", "ignore_playtime", "infinite_stamina",
        };
        for (String key : features) {
            boolean on = Config.getBool(configKeyOf(key), false);
            if (on) Native.setFeature(key, true);
        }

        if (Config.getBool("auto_use_items", false)) Native.setAutoUseItem(true);
        if (Config.getBool("infinite_items", false)) Native.setInfiniteItems(true);
        if (Config.getBool("rgb_text", false)) Native.setRgbText(true);
        if (Config.getBool("force_uppercase", false)) Native.setForceUppercase(true);
        if (Config.getBool("noclip", false)) Native.setNoclip(true);
        if (Config.getBool("anti_push", false)) Native.setAntiPush(true);

        float speed = Config.getFloat("speed", 1.0f);
        if (speed > 1.0f) Native.setSpeed(speed);
    }

    private static String configKeyOf(String featureKey) {
        return "feature." + featureKey;
    }

    private Button buildButton(String text, View.OnClickListener listener) {
        Button b = new Button(context);
        b.setText(text);
        b.setTextSize(TypedValue.COMPLEX_UNIT_PX, sp(14 * SCALE));
        b.setTextColor(COLOR_TEXT_BLACK); 
        b.setBackgroundDrawable(null); 
        b.setLayoutParams(new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                dp(40 * SCALE)));
        if (listener != null) {
            b.setOnClickListener(listener);
        }
        return b;
    }

    private LinearLayout buildMainContent() {
        LinearLayout content = newContentLayout();

        content.addView(buildMainButton("Toggle Sub Menus", new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                toggleSubMenus();
            }
        }));

        content.addView(buildMainButton("Export Save Data", new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                Tool.exportSaveData(hostActivity);
            }
        }));

        content.addView(buildMainButton("Import Save Data", new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                Tool.importSaveData(hostActivity);
            }
        }));

        content.addView(buildMainButton("Unlock all Fun Settings and Null Style", new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                Tool.onMainButtonClicked(hostActivity, "Unlock all Fun Settings and Null Style");
            }
        }));

        content.addView(buildMainButton("About", new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                Tool.onMainButtonClicked(hostActivity, "About");
            }
        }));

        content.addView(buildMainButton("Join Us", new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                Tool.onMainButtonClicked(hostActivity, "Join Us");
            }
        }));

        return content;
    }

    private Button buildMainButton(String text, View.OnClickListener listener) {
        Button btn = new Button(context);
        btn.setText(text);
        btn.setTextSize(TypedValue.COMPLEX_UNIT_PX, sp(14 * SCALE));
        btn.setTextColor(COLOR_TEXT_BLACK);
        btn.setBackgroundDrawable(null);

        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.setMargins(dp(2), dp(2), dp(2), dp(2));
        btn.setLayoutParams(lp);
        btn.setOnClickListener(listener);
        return btn;
    }
    
    private void toggleSubMenus() {
        if (windowManager == null) return;
        
        if (!areSubMenusHidden) {
            for (int i = 1; i < menuViews.size(); i++) {
                try {
                    View v = menuViews.get(i);
                    if (v.getParent() != null) {
                        windowManager.removeView(v);
                    }
                } catch (Exception ignored) {}
            }
            areSubMenusHidden = true;
        } else {
            for (int i = 1; i < menuViews.size(); i++) {
                try {
                    View v = menuViews.get(i);
                    if (v.getParent() == null) {
                        windowManager.addView(v, menuParamsList.get(i));
                    }
                } catch (Exception ignored) {}
            }
            areSubMenusHidden = false;
        }
    }

    private LinearLayout buildItemContent() {
        LinearLayout content = newContentLayout();
        content.addView(buildSectionTitle("<--  Items  -->"));

        CheckBox cbAutoUseItems = buildCheckBox("Auto Use Items", "auto_use_items", new android.widget.CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(android.widget.CompoundButton v, boolean checked) {
                Native.setAutoUseItem(checked);
            }
        });
        content.addView(cbAutoUseItems);

        CheckBox cbInfiniteItems = buildCheckBox("Infinite Items", "infinite_items", new android.widget.CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(android.widget.CompoundButton v, boolean checked) {
                Native.setInfiniteItems(checked);
            }
        });
        content.addView(cbInfiniteItems);

        content.addView(buildSectionTitle("<--  Text  -->"));

        final CheckBox cbRgbText = buildCheckBox("RGB Text", null, null);
        cbRgbText.setChecked(Config.getBool("rgb_text", false));
        cbRgbText.setOnCheckedChangeListener(new android.widget.CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(android.widget.CompoundButton v, boolean checked) {
                if (skipNextDispatch) return;
                if (checked) {
                    setCheckedSilently(cbRgbText, false);
                    confirmExperimental("RGB Text", new Runnable() {
                        @Override
                        public void run() {
                            if (Native.setRgbText(true)) {
                                Config.setBool("rgb_text", true);
                                Config.save();
                                setCheckedSilently(cbRgbText, true);
                            }
                        }
                    });
                } else {
                    Native.setRgbText(false);
                    Config.setBool("rgb_text", false);
                    Config.save();
                }
            }
        });
        content.addView(cbRgbText);

        final CheckBox cbForceUppercase = buildCheckBox("Force Uppercase", null, null);
        cbForceUppercase.setChecked(Config.getBool("force_uppercase", false));
        cbForceUppercase.setOnCheckedChangeListener(new android.widget.CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(android.widget.CompoundButton v, boolean checked) {
                if (skipNextDispatch) return;
                if (checked) {
                    setCheckedSilently(cbForceUppercase, false);
                    confirmExperimental("Force Uppercase", new Runnable() {
                        @Override
                        public void run() {
                            if (Native.setForceUppercase(true)) {
                                Config.setBool("force_uppercase", true);
                                Config.save();
                                setCheckedSilently(cbForceUppercase, true);
                            }
                        }
                    });
                } else {
                    Native.setForceUppercase(false);
                    Config.setBool("force_uppercase", false);
                    Config.save();
                }
            }
        });
        content.addView(cbForceUppercase);
        return content;
    }

    private boolean skipNextDispatch = false;

    private void setCheckedSilently(CheckBox cb, boolean checked) {
        if (cb == null) return;
        skipNextDispatch = true;
        try {
            cb.setChecked(checked);
        } finally {
            skipNextDispatch = false;
        }
    }

    private void confirmExperimental(String featureName, final Runnable onConfirm) {
        final android.app.Activity activity = hostActivity;
        if (activity == null || activity.isFinishing()) return;
        try {
            buildExperimentalDialog(activity, onConfirm);
        } catch (Throwable t) {
            Log.e(SENSOR_TAG, "confirmExperimental failed", t);
        }
    }

    private android.app.AlertDialog buildExperimentalDialog(android.app.Activity activity,
                                                            final Runnable onConfirm) {
        android.app.AlertDialog dialog = new android.app.AlertDialog.Builder(activity)
                .setTitle("Warning")
                .setMessage("This is an experimental feature!\n"
                        + "It may cause the game to crash or become unstable. Continue?\n\n"
                        + "Text effects only apply after switching scene or when the text updates.")
                .setNegativeButton("No", new android.content.DialogInterface.OnClickListener() {
                    @Override
                    public void onClick(android.content.DialogInterface d, int which) {
                        d.dismiss();
                    }
                })
                .setPositiveButton("Yes", new android.content.DialogInterface.OnClickListener() {
                    @Override
                    public void onClick(android.content.DialogInterface d, int which) {
                        d.dismiss();
                        onConfirm.run();
                    }
                })
                .create();

        dialog.setCanceledOnTouchOutside(false);
        dialog.setCancelable(false);
        dialog.show();
        return dialog;
    }

    private void applySpeed(float multiplier) {
        Config.setFloat("speed", multiplier);
        Config.save();
        Native.setSpeed(multiplier);
    }

    private LinearLayout buildMovementContent() {
        LinearLayout content = newContentLayout();
        content.addView(buildSectionTitle("<--  Main  -->"));

        CheckBox cbNoClip = buildCheckBox("No Cilp", "noclip", new android.widget.CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(android.widget.CompoundButton v, boolean checked) {
                Native.setNoclip(checked);
            }
        });
        content.addView(cbNoClip);

        CheckBox cbAntiPush = buildCheckBox("Anti Push", "anti_push", new android.widget.CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(android.widget.CompoundButton v, boolean checked) {
                Native.setAntiPush(checked);
            }
        });
        content.addView(cbAntiPush);

        content.addView(buildSectionTitle("<--  Speed  -->"));

        final SeekBar seekBar = new SeekBar(context);
        seekBar.setMax(SPEED_MAX_PROGRESS);

        seekBar.setLayoutParams(new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                dp(40 * SCALE)));
        content.addView(seekBar);

        final TextView tvSpeedVal = new TextView(context);
        tvSpeedVal.setTextSize(TypedValue.COMPLEX_UNIT_PX, sp(14 * SCALE));
        tvSpeedVal.setTextColor(COLOR_TEXT_BLACK);
        tvSpeedVal.setGravity(Gravity.CENTER);
        tvSpeedVal.setLayoutParams(new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT));
        content.addView(tvSpeedVal);

        seekBar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar bar, int progress, boolean fromUser) {
                float val = calculateRealSpeed(progress);
                if (val == Math.round(val)) {
                    tvSpeedVal.setText(String.format(Locale.US, "Speed: %.0f x", val));
                } else {
                    tvSpeedVal.setText(String.format(Locale.US, "Speed: %.1f x", val));
                }
                if (fromUser) {
                    applySpeed(val);
                }
            }

            @Override
            public void onStartTrackingTouch(SeekBar bar) {}

            @Override
            public void onStopTrackingTouch(SeekBar bar) {
                applySpeed(calculateRealSpeed(bar.getProgress()));
            }
        });

        final float savedSpeed = Config.getFloat("speed", 1.0f);
        int savedProgress = speedToProgress(savedSpeed);
        seekBar.setProgress(savedProgress);
        {
            float val = calculateRealSpeed(savedProgress);
            if (val == Math.round(val)) {
                tvSpeedVal.setText(String.format(Locale.US, "Speed: %.0f x", val));
            } else {
                tvSpeedVal.setText(String.format(Locale.US, "Speed: %.1f x", val));
            }
        }

        content.addView(buildSectionTitle("<--  Fly  -->"));

        content.addView(buildHoldButton("Up", 1f));
        content.addView(buildHoldButton("Down", -1f));

        return content;
    }

    private Button buildHoldButton(String text, final float sign) {
        final Button button = buildButton(text, null);
        final android.os.Handler handler = new android.os.Handler(android.os.Looper.getMainLooper());
        final Runnable[] tick = new Runnable[1];

        tick[0] = new Runnable() {
            @Override
            public void run() {
                Native.flyAdjust(sign * Native.flyGetStep());
                handler.postDelayed(tick[0], 60);
            }
        };

        button.setOnTouchListener(new View.OnTouchListener() {
            @Override
            public boolean onTouch(View v, android.view.MotionEvent event) {
                switch (event.getActionMasked()) {
                    case android.view.MotionEvent.ACTION_DOWN:
                        v.setPressed(true);
                        handler.removeCallbacks(tick[0]);
                        tick[0].run();
                        return true;
                    case android.view.MotionEvent.ACTION_UP:
                    case android.view.MotionEvent.ACTION_CANCEL:
                        v.setPressed(false);
                        handler.removeCallbacks(tick[0]);
                        return true;
                    default:
                        return false;
                }
            }
        });
        return button;
    }

    private static final int SPEED_MAX_PROGRESS = 190;

    private float calculateRealSpeed(int progress) {
        if (progress <= 0) return 1.0f;
        if (progress > SPEED_MAX_PROGRESS) progress = SPEED_MAX_PROGRESS;
        return Math.round((1.0f + progress * 0.1f) * 10f) / 10f;
    }

    private int speedToProgress(float speed) {
        if (speed <= 1.0f) return 0;
        if (speed > 20.0f) speed = 20.0f;
        int p = Math.round((speed - 1.0f) * 10f);
        if (p < 0) p = 0;
        if (p > SPEED_MAX_PROGRESS) p = SPEED_MAX_PROGRESS;
        return p;
    }

    private LinearLayout buildPlayerContent() {
        LinearLayout content = newContentLayout();
        content.addView(buildSectionTitle("<--  Main  -->"));

        CheckBox cbIgnoreBaldi = buildCheckBox("Ignore Baldi", "feature.ignore_baldi", toggle("ignore_baldi"));
        content.addView(cbIgnoreBaldi);

        CheckBox cbIgnoreNull = buildCheckBox("Ignore Null", "feature.ignore_null", toggle("ignore_null"));
        content.addView(cbIgnoreNull);

        CheckBox cbIgnoreCrafters = buildCheckBox("Ignore Crafters", "feature.ignore_crafters", toggle("ignore_crafters"));
        content.addView(cbIgnoreCrafters);

        CheckBox cbIgnorePrincipal = buildCheckBox("Ignore Principal", "feature.ignore_principal", toggle("ignore_principal"));
        content.addView(cbIgnorePrincipal);

        CheckBox cbIgnorePlaytime = buildCheckBox("Ignore Playtime", "feature.ignore_playtime", toggle("ignore_playtime"));
        content.addView(cbIgnorePlaytime);

        CheckBox cbInfiniteStamina = buildCheckBox("Infinite Stamina", "feature.infinite_stamina", toggle("infinite_stamina"));
        content.addView(cbInfiniteStamina);

        return content;
    }
    private android.widget.CompoundButton.OnCheckedChangeListener toggle(final String key) {
        return new android.widget.CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(android.widget.CompoundButton buttonView, boolean isChecked) {
                Native.setFeature(key, isChecked);
            }
        };
    }

    private int dp(float value) {
        float density = context.getResources().getDisplayMetrics().density;
        return (int) (value * density + 0.5f);
    }

    private float sp(float value) {
        float scaledDensity = context.getResources().getDisplayMetrics().scaledDensity;
        return value * scaledDensity;
    }
}
