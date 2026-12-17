package in.rvproject.glovevoice;

import android.app.Activity;
import android.content.ContentValues;
import android.content.Intent;
import android.content.res.Configuration;
import android.database.Cursor;
import android.database.sqlite.SQLiteDatabase;
import android.graphics.Color;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.os.*;
import android.speech.tts.*;
import android.view.View;
import android.webkit.*;
import java.io.*;
import java.net.*;
import java.util.Locale;
import java.util.concurrent.*;
import org.json.*;

public class MainActivity extends Activity {
    private WebView page;
    private SQLiteDatabase db;
    private TextToSpeech speech;
    private boolean voiceReady, foreground, ready;
    private int session;
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final ExecutorService requests = Executors.newSingleThreadExecutor();
    private String lastId, lastWord;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        db = openOrCreateDatabase("phrases.db", MODE_PRIVATE, null);
        db.execSQL("CREATE TABLE IF NOT EXISTS history (id INTEGER PRIMARY KEY, time INTEGER, en TEXT, lang TEXT, translation TEXT)");
        page = new WebView(this);
        setContentView(page);
        page.setOnApplyWindowInsetsListener((v, insets) -> {
            v.setPadding(insets.getSystemWindowInsetLeft(), insets.getSystemWindowInsetTop(),
                insets.getSystemWindowInsetRight(), insets.getSystemWindowInsetBottom());
            return insets.consumeSystemWindowInsets();
        });
        page.getSettings().setJavaScriptEnabled(true);
        page.getSettings().setDomStorageEnabled(true);
        page.getSettings().setAllowContentAccess(false);
        page.getSettings().setBlockNetworkLoads(true);
        page.addJavascriptInterface(new Bridge(), "Glove");
        page.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest req) { return true; }
            @Override public void onPageFinished(WebView view, String url) {
                ready = true;
                call("onAppearance", isNight());
                if (foreground) restart();
            }
        });
        speech = new TextToSpeech(this, status -> voiceReady = status == TextToSpeech.SUCCESS);
        page.loadUrl("file:///android_asset/index.html");
    }
    private boolean isNight() {
        return (getResources().getConfiguration().uiMode & Configuration.UI_MODE_NIGHT_MASK) == Configuration.UI_MODE_NIGHT_YES;
    }
    @Override public void onConfigurationChanged(Configuration c) {
        super.onConfigurationChanged(c);
        call("onAppearance", isNight());
    }
    private void call(String function, Object... args) {
        if (!ready) return;
        JSONArray array = new JSONArray();
        for (Object a : args) array.put(a);
        page.evaluateJavascript("window." + function + ".apply(null," + array.toString() + ")", null);
    }
    @Override public void onResume() { super.onResume(); foreground = true; if (ready) restart(); }
    @Override public void onPause() {
        foreground = false; session++; ui.removeCallbacksAndMessages(null);
        if (speech != null) speech.stop();
        super.onPause();
    }
    @Override public void onDestroy() {
        requests.shutdownNow();
        if (speech != null) speech.shutdown();
        ready = false; page.removeJavascriptInterface("Glove"); page.destroy(); db.close();
        super.onDestroy();
    }
    private void restart() {
        final int token = ++session;
        call("onConnection", "Connecting");
        poll(token);
    }
    private String fetch() throws Exception {
        ConnectivityManager cm = (ConnectivityManager)getSystemService(CONNECTIVITY_SERVICE);
        Network wifi = null;
        for (Network net : cm.getAllNetworks()) {
            NetworkCapabilities caps = cm.getNetworkCapabilities(net);
            if (caps != null && caps.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)) { wifi = net; break; }
        }
        if (wifi == null) throw new IOException();
        HttpURLConnection c = (HttpURLConnection)wifi.openConnection(new URL("http://192.168.4.1/latest"), Proxy.NO_PROXY);
        try {
            c.setInstanceFollowRedirects(false); c.setUseCaches(false);
            c.setConnectTimeout(1300); c.setReadTimeout(1300);
            if (c.getResponseCode() != 200) throw new IOException();
            try (InputStream in = c.getInputStream(); ByteArrayOutputStream bytes = new ByteArrayOutputStream()) {
                byte[] buf = new byte[256];
                int n;
                while ((n = in.read(buf)) != -1) {
                    if (bytes.size() + n > 512) throw new IOException();
                    bytes.write(buf, 0, n);
                }
                String line = bytes.toString("UTF-8").trim();
                if (!line.matches("[0-9]{1,10}\\|[A-Za-z ]{0,120}")) throw new IOException();
                return line;
            }
        } finally { c.disconnect(); }
    }
    private void poll(final int token) {
        if (!foreground || token != session) return;
        requests.execute(() -> {
            String reply;
            try { reply = fetch(); } catch (Exception e) { reply = null; }
            final String result = reply;
            ui.post(() -> {
                if (!foreground || token != session) return;
                call("onConnection", result == null ? "Waiting for glove" : "Connected");
                if (result != null) {
                    int bar = result.indexOf('|');
                    String id = result.substring(0, bar);
                    String word = result.substring(bar + 1).trim().toUpperCase(Locale.ROOT);
                    if (lastId != null && !(lastId.equals(id) && word.equals(lastWord)) && !word.isEmpty())
                        call("onPhrase", word);
                    lastId = id; lastWord = word;
                }
                ui.postDelayed(() -> poll(token), result == null ? 1300 : 300);
            });
        });
    }
    public class Bridge {
        @JavascriptInterface public boolean night() { return isNight(); }
        @JavascriptInterface public void wifi() { runOnUiThread(() -> startActivity(new Intent(android.provider.Settings.ACTION_WIFI_SETTINGS))); }
        @JavascriptInterface public void chrome(boolean dark) { runOnUiThread(() -> {
            int color = Color.parseColor(dark ? "#121D1C" : "#F5F7F2");
            page.setBackgroundColor(color); getWindow().setStatusBarColor(color); getWindow().setNavigationBarColor(color);
            int flags = dark ? 0 : View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR;
            if (!dark && Build.VERSION.SDK_INT >= 26) flags |= View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR;
            getWindow().getDecorView().setSystemUiVisibility(flags);
        }); }
        @JavascriptInterface public long save(String en, String lang, String translation) {
            ContentValues v = new ContentValues();
            v.put("time", System.currentTimeMillis()); v.put("en", en); v.put("lang", lang); v.put("translation", translation);
            return db.insert("history", null, v);
        }
        @JavascriptInterface public String history(long before) {
            JSONArray rows = new JSONArray();
            try (Cursor c = db.rawQuery("SELECT id,time,en,lang,translation FROM history WHERE id < ? ORDER BY id DESC LIMIT 41", new String[]{String.valueOf(before)})) {
                while (c.moveToNext()) rows.put(new JSONArray().put(c.getLong(0)).put(c.getLong(1)).put(c.getString(2)).put(c.getString(3)).put(c.getString(4)));
            }
            return rows.toString();
        }
        @JavascriptInterface public void speak(String text, String lang, double speed) {
            runOnUiThread(() -> {
                if (!voiceReady) { call("onVoiceMessage","Speech engine unavailable or still starting. Check Android text-to-speech settings and try again."); return; }
                Locale locale = Locale.forLanguageTag(lang + "-IN");
                Voice best = null;
                java.util.Set<Voice> voices = speech.getVoices();
                if (voices != null) for (Voice voice : voices) {
                    if (voice.isNetworkConnectionRequired() || !voice.getLocale().getLanguage().equals(locale.getLanguage())) continue;
                    if (voice.getFeatures() != null && voice.getFeatures().contains(TextToSpeech.Engine.KEY_FEATURE_NOT_INSTALLED)) continue;
                    if (best == null || voice.getLocale().equals(locale)) best = voice;
                    if (voice.getLocale().equals(locale)) break;
                }
                if (best == null || speech.setVoice(best) != TextToSpeech.SUCCESS) {
                    call("onVoiceMessage","Install an offline voice for this language in Android text-to-speech settings, then reopen Glove Voice."); return;
                }
                speech.setSpeechRate((float)speed);
                if (speech.speak(text, TextToSpeech.QUEUE_FLUSH, null, "phrase") == TextToSpeech.ERROR)
                    call("onVoiceMessage","Playback failed. Check the phone’s media volume and voice settings.");
                else call("onVoiceMessage","");
            });
        }
    }
}
