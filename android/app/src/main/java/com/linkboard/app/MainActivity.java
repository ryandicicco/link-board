package com.linkboard.app;

import android.Manifest;
import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowManager;
import android.webkit.GeolocationPermissions;
import android.webkit.JavascriptInterface;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceError;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

import androidx.swiperefreshlayout.widget.SwipeRefreshLayout;

import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;

/**
 * A thin shell around the live board, like the iOS app: board changes show up without reinstalling.
 * Adds full screen, a keep-awake that really holds the screen on, pull to refresh, links opening in the browser,
 * an offline screen, location for the board's optional "pick by my location", and a banner when a new APK is out.
 */
public class MainActivity extends Activity {
    static final String BOARD = "https://ryandicicco.github.io/link-board/?app=android";
    static final String HOST = "ryandicicco.github.io";
    static final String VERSION_URL = "https://ryandicicco.github.io/link-board/android-version.json";
    static final int WOOD = 0xFF2A1D14, CREAM = 0xFFF1DCBD, INK = 0xFF3B2413;
    static final int REQ_LOCATION = 7;

    WebView web;
    SwipeRefreshLayout pull;
    View offline;
    LinearLayout banners;
    long lastLoad = 0;
    boolean failed = false;
    // A location request from the page that's waiting on Android's permission prompt
    String geoOrigin;
    GeolocationPermissions.Callback geoCallback;

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        // Draw behind the system bars on every Android version (15+ does this anyway), then pad for them below
        if (android.os.Build.VERSION.SDK_INT >= 30) getWindow().setDecorFitsSystemWindows(false);
        else getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(WOOD);
        // Keep the board clear of the status bar, camera cutout and navigation bar, so the page's window height is
        // exactly what's visible and its fit-to-screen code can size the map to fill it.
        root.setOnApplyWindowInsetsListener((v, insets) -> {
            if (android.os.Build.VERSION.SDK_INT >= 30) {
                android.graphics.Insets i = insets.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
                v.setPadding(i.left, i.top, i.right, i.bottom);
            } else padOld(v, insets);
            return insets;
        });

        web = new WebView(this);
        web.setBackgroundColor(WOOD);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);       // settings and the API key live in the page's local storage
        s.setGeolocationEnabled(true);
        s.setMediaPlaybackRequiresUserGesture(false);
        s.setSupportMultipleWindows(false); // target="_blank" links come through shouldOverrideUrlLoading below
        s.setUserAgentString(s.getUserAgentString() + " LinkBoardAndroid/" + BuildConfig.VERSION_NAME);
        web.addJavascriptInterface(new Bridge(), "LinkBoardAndroid");
        web.setWebViewClient(new Client());
        web.setWebChromeClient(new Chrome());

        pull = new SwipeRefreshLayout(this);
        pull.setColorSchemeColors(INK);
        pull.setProgressBackgroundColorSchemeColor(CREAM);
        pull.addView(web, new ViewGroup.LayoutParams(-1, -1));
        pull.setOnRefreshListener(() -> load(true));
        root.addView(pull, new FrameLayout.LayoutParams(-1, -1));

        offline = offlineView();
        offline.setVisibility(View.GONE);
        root.addView(offline, new FrameLayout.LayoutParams(-1, -1));

        banners = new LinearLayout(this);
        banners.setOrientation(LinearLayout.VERTICAL);
        FrameLayout.LayoutParams bp = new FrameLayout.LayoutParams(-1, -2, Gravity.TOP);
        bp.setMargins(dp(12), dp(6), dp(12), 0);
        root.addView(banners, bp);

        setContentView(root);
        if (saved != null) web.restoreState(saved); else load(false);
    }

    @Override protected void onSaveInstanceState(Bundle out) { super.onSaveInstanceState(out); web.saveState(out); }

    /** Coming back to the app: pick up any new version of the board, then check for a new APK. */
    @Override
    protected void onResume() {
        super.onResume();
        web.onResume();
        if (System.currentTimeMillis() - lastLoad > 5 * 60 * 1000) load(true);
        checkForUpdate();
    }

    @Override protected void onPause() { web.onPause(); super.onPause(); }

    @Override
    @SuppressWarnings("deprecation")
    public void onBackPressed() { if (web.canGoBack()) web.goBack(); else super.onBackPressed(); }

    void load(boolean fresh) {
        failed = false;
        if (fresh) web.getSettings().setCacheMode(WebSettings.LOAD_NO_CACHE);
        web.loadUrl(BOARD);
        web.getSettings().setCacheMode(WebSettings.LOAD_DEFAULT);
        lastLoad = System.currentTimeMillis();
    }

    /** Lets the board ask the app to keep the screen awake (Settings > Keep screen awake). Same message as on iOS. */
    class Bridge {
        @JavascriptInterface
        public void postMessage(String json) {
            try {
                JSONObject m = new JSONObject(json);
                if (!m.has("awake")) return;
                boolean awake = m.getBoolean("awake");
                runOnUiThread(() -> {
                    if (awake) getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                    else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                });
            } catch (Exception ignored) { }
        }
    }

    class Client extends WebViewClient {
        // Keep the board in the app; send everything else (GitHub, alert links, store links) to the browser.
        // Embedded frames (the GoodMaps station maps) load inside.
        @Override
        public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest req) {
            Uri u = req.getUrl();
            if (!req.isForMainFrame() || HOST.equals(u.getHost()) || "about".equals(u.getScheme())) return false;
            try { startActivity(new Intent(Intent.ACTION_VIEW, u)); } catch (ActivityNotFoundException ignored) { }
            return true;
        }

        @Override
        public void onReceivedError(WebView view, WebResourceRequest req, WebResourceError err) {
            if (req.isForMainFrame()) { failed = true; offline.setVisibility(View.VISIBLE); pull.setRefreshing(false); }
        }

        @Override
        public void onPageFinished(WebView view, String url) {
            pull.setRefreshing(false);
            if (!failed) offline.setVisibility(View.GONE);
        }
    }

    class Chrome extends WebChromeClient {
        // The board only asks for location when "Pick home or work station by my location" is on.
        @Override
        public void onGeolocationPermissionsShowPrompt(String origin, GeolocationPermissions.Callback cb) {
            if (!origin.contains(HOST)) { cb.invoke(origin, false, false); return; } // e.g. the embedded maps
            if (checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) == PackageManager.PERMISSION_GRANTED) {
                cb.invoke(origin, true, false);
            } else {
                geoOrigin = origin; geoCallback = cb;
                requestPermissions(new String[]{Manifest.permission.ACCESS_FINE_LOCATION, Manifest.permission.ACCESS_COARSE_LOCATION}, REQ_LOCATION);
            }
        }
    }

    @Override
    public void onRequestPermissionsResult(int code, String[] perms, int[] results) {
        if (code != REQ_LOCATION || geoCallback == null) return;
        boolean ok = false;
        for (int r : results) ok |= r == PackageManager.PERMISSION_GRANTED;
        geoCallback.invoke(geoOrigin, ok, false);
        geoCallback = null;
    }

    /** Is there a newer APK? (Board changes don't need one; they load live.) */
    void checkForUpdate() {
        new Thread(() -> {
            try {
                HttpURLConnection c = (HttpURLConnection) new URL(VERSION_URL + "?t=" + System.currentTimeMillis()).openConnection();
                c.setConnectTimeout(8000); c.setReadTimeout(8000); c.setUseCaches(false);
                InputStream in = c.getInputStream();
                ByteArrayOutputStream b = new ByteArrayOutputStream();
                byte[] buf = new byte[4096]; int n;
                while ((n = in.read(buf)) > 0) b.write(buf, 0, n);
                JSONObject v = new JSONObject(b.toString("UTF-8"));
                if (v.optInt("build", 0) > BuildConfig.VERSION_CODE) {
                    String notes = v.optString("notes", "");
                    String apk = v.optString("apk", "https://github.com/ryandicicco/link-board/tree/main/android");
                    new Handler(Looper.getMainLooper()).post(() -> showUpdate(notes, apk));
                }
            } catch (Exception ignored) { } // offline or the file isn't there: try again next time
        }).start();
    }

    void showUpdate(String notes, String apk) {
        if (banners.findViewWithTag("update") != null) return;
        LinearLayout card = new LinearLayout(this);
        card.setTag("update");
        card.setOrientation(LinearLayout.VERTICAL);
        card.setPadding(dp(14), dp(12), dp(14), dp(10));
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(CREAM); bg.setCornerRadius(dp(12)); bg.setStroke(dp(2), 0x993B2413);
        card.setBackground(bg);
        card.setElevation(dp(6));
        TextView t = text("App update available", 16, true, INK);
        TextView m = text((notes.isEmpty() ? "" : notes + " ") + "Download the new APK and open it to install over this one. Your settings stay.", 14, false, INK);
        LinearLayout row = new LinearLayout(this);
        row.setGravity(Gravity.END);
        Button later = flatButton("Later", v -> banners.removeView(card));
        Button get = flatButton("Download", v -> {
            try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(apk))); } catch (ActivityNotFoundException ignored) { }
            banners.removeView(card);
        });
        row.addView(later); row.addView(get);
        card.addView(t); card.addView(m); card.addView(row);
        banners.addView(card);
    }

    View offlineView() {
        LinearLayout v = new LinearLayout(this);
        v.setOrientation(LinearLayout.VERTICAL);
        v.setGravity(Gravity.CENTER);
        v.setBackgroundColor(WOOD);
        v.setPadding(dp(32), 0, dp(32), 0);
        v.addView(text("Can't reach the board", 20, true, CREAM));
        TextView sub = text("Check your connection, then try again.", 15, false, CREAM);
        sub.setAlpha(.8f);
        sub.setPadding(0, dp(6), 0, dp(16));
        v.addView(sub);
        Button retry = new Button(this);
        retry.setText("Try again");
        retry.setAllCaps(false);
        retry.setTextColor(INK);
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(CREAM); bg.setCornerRadius(dp(10));
        retry.setBackground(bg);
        retry.setPadding(dp(22), 0, dp(22), 0);
        retry.setOnClickListener(x -> load(true));
        v.addView(retry, new LinearLayout.LayoutParams(-2, dp(44)));
        v.setClickable(true); // don't let taps fall through to the page underneath
        return v;
    }

    TextView text(String s, int sp, boolean bold, int color) {
        TextView t = new TextView(this);
        t.setText(s); t.setTextSize(sp); t.setTextColor(color); t.setGravity(Gravity.START);
        if (bold) t.setTypeface(Typeface.DEFAULT_BOLD);
        return t;
    }

    Button flatButton(String label, View.OnClickListener l) {
        Button b = new Button(this, null, android.R.attr.borderlessButtonStyle);
        b.setText(label); b.setAllCaps(false); b.setTextColor(INK); b.setTypeface(Typeface.DEFAULT_BOLD);
        b.setOnClickListener(l);
        return b;
    }

    @SuppressWarnings("deprecation")
    static void padOld(View v, WindowInsets in) {   // Android 8 to 10
        v.setPadding(in.getSystemWindowInsetLeft(), in.getSystemWindowInsetTop(), in.getSystemWindowInsetRight(), in.getSystemWindowInsetBottom());
    }

    int dp(int v) { return Math.round(v * getResources().getDisplayMetrics().density); }
}
