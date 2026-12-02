package bbcr.mod.menu;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;

public class ProxyActivity extends Activity {

    public static final String EXTRA_REQUEST = "bbcr.request";
    public static final String EXTRA_TITLE = "bbcr.title";

    private int mRequest = 0;
    private boolean mLaunched = false;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        JavaLog.i("ProxyActivity: onCreate");

        Intent incoming = getIntent();
        if (incoming == null) {
            JavaLog.e("ProxyActivity: no intent, finishing");
            finish();
            return;
        }

        mRequest = incoming.getIntExtra(EXTRA_REQUEST, 0);
        JavaLog.i("ProxyActivity: request=" + mRequest);

        final Intent intent = buildPickerIntent(mRequest, incoming.getStringExtra(EXTRA_TITLE));
        if (intent == null) {
            JavaLog.e("ProxyActivity: unknown request " + mRequest);
            finish();
            return;
        }
        getWindow().getDecorView().post(new Runnable() {
            @Override
            public void run() {
                launchPicker(intent);
            }
        });
    }

    private Intent buildPickerIntent(int request, String title) {
        if (request == Tool.REQUEST_EXPORT_SAVE) {
            Intent intent = new Intent(Intent.ACTION_CREATE_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            intent.setType("application/zip");
            if (title != null) intent.putExtra(Intent.EXTRA_TITLE, title);
            return intent;
        }
        if (request == Tool.REQUEST_IMPORT_SAVE) {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            intent.setType("*/*");
            intent.putExtra(Intent.EXTRA_MIME_TYPES,
                    new String[]{"application/zip", "application/octet-stream", "*/*"});
            return intent;
        }
        return null;
    }

    private void launchPicker(Intent intent) {
        if (mLaunched) return;
        mLaunched = true;
        try {
            JavaLog.i("ProxyActivity: startActivityForResult " + intent.getAction());
            startActivityForResult(intent, mRequest);
        } catch (Throwable t) {
            JavaLog.e("ProxyActivity: cannot start picker", t);
            Tool.onPickerFailed(mRequest, t.getMessage() != null ? t.getMessage() : t.toString());
            finish();
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        JavaLog.i("ProxyActivity: onResume");
    }

    @Override
    protected void onPause() {
        super.onPause();
        JavaLog.i("ProxyActivity: onPause");
    }

    @Override
    protected void onDestroy() {
        JavaLog.i("ProxyActivity: onDestroy, launched=" + mLaunched);
        super.onDestroy();
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        JavaLog.i("ProxyActivity: onActivityResult code=" + requestCode
                + " result=" + resultCode + " data=" + data);
        super.onActivityResult(requestCode, resultCode, data);

        if (resultCode == RESULT_OK && data != null) {
            Uri uri = data.getData();
            if (uri != null) {
                try {
                    final int flags = data.getFlags()
                            & (Intent.FLAG_GRANT_READ_URI_PERMISSION
                            | Intent.FLAG_GRANT_WRITE_URI_PERMISSION);
                    if (flags != 0) {
                        getContentResolver().takePersistableUriPermission(uri, flags);
                    }
                } catch (Throwable t) {
                    JavaLog.e("ProxyActivity: takePersistableUriPermission failed", t);
                }
                Tool.onPickerResult(requestCode, this, uri);
            } else {
                JavaLog.e("ProxyActivity: null uri");
                Tool.onPickerCancelled(requestCode);
            }
        } else {
            JavaLog.i("ProxyActivity: cancelled or no data");
            Tool.onPickerCancelled(requestCode);
        }
        finish();
    }
}
