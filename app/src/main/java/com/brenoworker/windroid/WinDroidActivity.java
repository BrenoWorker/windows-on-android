package com.brenoworker.windroid;

import android.annotation.SuppressLint;
import android.app.NativeActivity;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.view.Display;
import android.view.DisplayCutout;
import android.view.PixelCopy;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.PointerIcon;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.webkit.CookieManager;
import android.webkit.JavascriptInterface;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebStorage;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;
import android.widget.PopupWindow;

import org.json.JSONArray;
import org.json.JSONObject;

import java.nio.charset.StandardCharsets;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.atomic.AtomicInteger;

public class WinDroidActivity extends NativeActivity {

    private static final String CHROME_PACKAGE = "com.android.chrome";

    private static final String HOOK = "(function(){"
            + "if(window.__wd)return;window.__wd=1;"
            + "var KC={ArrowLeft:37,ArrowUp:38,ArrowRight:39,ArrowDown:40,Enter:13,' ':32,Escape:27,Backspace:8,Tab:9,Delete:46,Home:36,End:35,Shift:16,Control:17,Alt:18};"
            + "var kcode=function(k){if(k==' ')return 'Space';if(k.length==1){var c=k.toUpperCase();"
            + "if(c>='A'&&c<='Z')return 'Key'+c;if(c>='0'&&c<='9')return 'Digit'+c;}return k;};"
            + "var knum=function(k){if(KC[k])return KC[k];if(k.length==1)return k.toUpperCase().charCodeAt(0);return 0;};"
            + "var ktgt=function(){var a=document.activeElement;if(a&&a!==document.body&&a!==document.documentElement)return a;"
            + "var f=document.fullscreenElement||document.webkitFullscreenElement;"
            + "var c=(f&&f.tagName=='CANVAS')?f:((f&&f.querySelector&&f.querySelector('canvas'))||document.querySelector('canvas'));"
            + "return c||document.body||document;};"
            + "var kev=function(t,type,k){var n=knum(k);var cc=type=='keypress'?(k.length==1?k.charCodeAt(0):n):0;"
            + "var e=new KeyboardEvent(type,{key:k,code:kcode(k),keyCode:n,which:n,charCode:cc,bubbles:true,cancelable:true,composed:true});"
            + "try{Object.defineProperty(e,'keyCode',{get:function(){return n;}});Object.defineProperty(e,'which',{get:function(){return type=='keypress'?cc:n;}});"
            + "Object.defineProperty(e,'charCode',{get:function(){return cc;}});}catch(x){}"
            + "return t.dispatchEvent(e);};"
            + "var held={};"
            + "window.__wdPad=function(k,d){var t=ktgt();if(d){held[k]=1;var ok=kev(t,'keydown',k);"
            + "if(ok&&(k.length==1||k=='Enter'))kev(t,'keypress',k);return ok;}"
            + "if(!held[k])return true;delete held[k];return kev(t,'keyup',k);};"
            + "window.__wdTap=function(k){var ok=window.__wdPad(k,true);window.__wdPad(k,false);return ok;};"
            + "document.addEventListener('click',function(e){var a=e.target&&e.target.closest?e.target.closest('a[download]'):null;"
            + "if(a)window.__wdDlName=a.getAttribute('download')||'';},true);"
            + "try{var oc=HTMLAnchorElement.prototype.click;HTMLAnchorElement.prototype.click=function(){"
            + "if(this.hasAttribute('download'))window.__wdDlName=this.getAttribute('download')||'';return oc.apply(this,arguments);};}catch(x){}"
            + "window.__wdEmit=function(d){try{window.dispatchEvent(new CustomEvent('windroid',{detail:d}));}catch(x){}};"
            + "var ed=function(e){if(!e)return false;if(e.isContentEditable)return true;"
            + "var t=(e.tagName||'').toUpperCase();if(t=='TEXTAREA')return !e.readOnly&&!e.disabled;"
            + "if(t!='INPUT')return false;"
            + "return !/^(button|submit|checkbox|radio|range|color|file|image|reset|hidden)$/i.test(e.type||'')&&!e.readOnly&&!e.disabled;};"
            + "var say=function(v){try{WinDroid.focus(v);}catch(x){}};"
            + "document.addEventListener('focusin',function(e){if(ed(e.target))window.__wdTarget=e.target;say(ed(e.target));},true);"
            + "document.addEventListener('focusout',function(){setTimeout(function(){say(ed(document.activeElement));},60);},true);"
            + "document.addEventListener('touchend',function(e){if(ed(e.target)){window.__wdTarget=e.target;say(true);}},true);"
            + "var tg=function(){var a=document.activeElement;if(ed(a))return a;var t=window.__wdTarget;"
            + "if(t&&t.isConnected&&ed(t))return t;return null;};"
            + "var setv=function(e,v){var p=(e.tagName||'').toUpperCase()=='TEXTAREA'?HTMLTextAreaElement.prototype:HTMLInputElement.prototype;"
            + "var d=Object.getOwnPropertyDescriptor(p,'value');if(d&&d.set)d.set.call(e,v);else e.value=v;"
            + "e.dispatchEvent(new Event('input',{bubbles:true}));};"
            + "var sel=function(e){try{var s=e.selectionStart,n=e.selectionEnd;if(typeof s=='number')return [s,n];}catch(x){}"
            + "return [e.value.length,e.value.length];};"
            + "var setsel=function(e,p){try{e.setSelectionRange(p,p);}catch(x){}};"
            + "var ins=function(e,t){if(e.isContentEditable){document.execCommand('insertText',false,t);return;}"
            + "var r=sel(e);setv(e,e.value.slice(0,r[0])+t+e.value.slice(r[1]));setsel(e,r[0]+t.length);};"
            + "window.__wdInsert=function(t){var e=tg();if(!e){for(var i=0;i<t.length;i++)window.__wdTap(t.charAt(i));return;}if(document.activeElement!==e){try{e.focus();}catch(x){}}ins(e,t);};"
            + "window.__wdKey=function(k){var e=tg();"
            + "if(!e){if(!window.__wdTap(k))return;if(k=='ArrowDown')window.scrollBy(0,80);if(k=='ArrowUp')window.scrollBy(0,-80);"
            + "if(k=='Home')window.scrollTo(0,0);if(k=='End')window.scrollTo(0,document.body.scrollHeight);return;}"
            + "if(document.activeElement!==e){try{e.focus();}catch(x){}}"
            + "var ok=e.dispatchEvent(new KeyboardEvent('keydown',{key:k,code:k,bubbles:true,cancelable:true}));"
            + "if(!ok)return;"
            + "if(e.isContentEditable){if(k=='Backspace')document.execCommand('delete');"
            + "else if(k=='Delete')document.execCommand('forwardDelete');"
            + "else if(k=='Enter')document.execCommand('insertParagraph');return;}"
            + "var r=sel(e),v=e.value;"
            + "if(k=='Backspace'){var s=r[0];if(r[0]==r[1]&&s>0)s--;setv(e,v.slice(0,s)+v.slice(r[1]));setsel(e,s);}"
            + "else if(k=='Delete'){var n=r[1];if(r[0]==n&&n<v.length)n++;setv(e,v.slice(0,r[0])+v.slice(n));setsel(e,r[0]);}"
            + "else if(k=='ArrowLeft')setsel(e,Math.max(0,r[0]-1));"
            + "else if(k=='ArrowRight')setsel(e,Math.min(v.length,r[1]+1));"
            + "else if(k=='Home')setsel(e,0);"
            + "else if(k=='End')setsel(e,v.length);"
            + "else if(k=='Enter'){if((e.tagName||'').toUpperCase()=='TEXTAREA'){ins(e,'\\n');}"
            + "else{e.dispatchEvent(new KeyboardEvent('keypress',{key:'Enter',bubbles:true}));"
            + "e.dispatchEvent(new KeyboardEvent('keyup',{key:'Enter',bubbles:true}));"
            + "var f=e.form;if(f){if(f.requestSubmit)f.requestSubmit();else f.submit();}}}};"
            + "say(ed(document.activeElement));"
            + "})();";

    private final Map<Integer, Browser> browsers = new ConcurrentHashMap<>();
    private final AtomicInteger nextId = new AtomicInteger(1);
    private volatile int insetLeft;
    private volatile int insetTop;
    private volatile int insetRight;
    private volatile int insetBottom;
    private WebView spare;
    private BluetoothHub bluetooth;
    private WinRuntime winRuntime;
    private SoundFx sounds;
    private Downloads downloads;
    private Extensions extensions;
    private WebCache webCache;
    private CursorOverlay cursor;
    private boolean pointerHidden;

    private final class Browser {
        final int id;
        WebView web;
        FrameLayout frame;
        PopupWindow popup;
        String defaultAgent;
        volatile String agent = "";
        volatile String url = "";
        volatile String title = "";
        volatile int progress = 100;
        volatile boolean canBack;
        volatile boolean canForward;
        volatile boolean loading;
        volatile boolean editable;
        volatile boolean desktop;
        boolean desktopAgent;
        Object desktopScript;
        boolean storeRetried;
        volatile int[] snapshot;
        boolean parked;
        boolean capturing;
        boolean wantVisible;
        int px;
        int py;
        int pw = 1;
        int ph = 1;
        int hw = 1;
        int hh = 1;
        int parkW;
        int parkH;
        int captureSeq;
        GamePad pad;
        View custom;
        WebChromeClient.CustomViewCallback customCallback;
        volatile boolean apiFullscreen;
        volatile boolean controls;
        volatile boolean fullscreen;
        boolean shown;

        Browser(int id) {
            this.id = id;
        }

        void sync() {
            if (web == null) return;
            canBack = web.canGoBack();
            canForward = web.canGoForward();
            String u = web.getUrl();
            if (u != null) url = u;
        }
    }

    private final class PageBridge {
        private final Browser browser;

        PageBridge(Browser b) {
            browser = b;
        }

        @JavascriptInterface
        public void focus(boolean editable) {
            browser.editable = editable;
        }

        @JavascriptInterface
        public void saveDownload(String name, String dataUrl) {
            if (downloads == null) return;
            String n = name;
            if (n == null || n.isEmpty()) {
                String mime = null;
                if (dataUrl != null && dataUrl.startsWith("data:")) {
                    int end = dataUrl.indexOf(';');
                    int comma = dataUrl.indexOf(',');
                    int stop = end > 0 && (comma < 0 || end < comma) ? end : comma;
                    if (stop > 5) mime = dataUrl.substring(5, stop);
                }
                n = android.webkit.URLUtil.guessFileName("download", null, mime);
            }
            downloads.saveDataUrl(n, dataUrl == null ? "" : dataUrl);
        }

        @JavascriptInterface
        public void installExtension(String id) {
            if (extensions != null) extensions.installFromPage(browser.id, id);
        }

        @JavascriptInterface
        public String version() {
            return API_VERSION;
        }

        @JavascriptInterface
        public String info() {
            try {
                JSONObject o = new JSONObject();
                o.put("platform", "WinDroid");
                o.put("version", API_VERSION);
                o.put("model", Build.MODEL);
                o.put("manufacturer", Build.MANUFACTURER);
                o.put("android", Build.VERSION.RELEASE);
                o.put("sdk", Build.VERSION.SDK_INT);
                o.put("touch", true);
                o.put("fullscreen", browser.fullscreen);
                o.put("controls", browser.controls);
                return o.toString();
            } catch (Exception e) {
                return "{}";
            }
        }

        @JavascriptInterface
        public void fullscreen(final boolean on) {
            runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (on) {
                        browser.apiFullscreen = true;
                        refreshGame(browser);
                    } else {
                        exitFullscreen(browser);
                    }
                }
            });
        }

        @JavascriptInterface
        public boolean isFullscreen() {
            return browser.fullscreen;
        }

        @JavascriptInterface
        public void controls(final boolean show) {
            runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    browser.controls = show;
                    refreshGame(browser);
                }
            });
        }

        @JavascriptInterface
        public boolean hasControls() {
            return browser.controls;
        }

        @JavascriptInterface
        public void setControls(final String json) {
            runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (browser.pad != null) browser.pad.configure(json);
                }
            });
        }

        @JavascriptInterface
        public void vibrate(int ms) {
            vibrateFor(Math.max(1, Math.min(ms, 2000)));
        }

        @JavascriptInterface
        public void save(String key, String value) {
            String k = storageKey(browser, key);
            if (k == null) return;
            if (value == null) storage().edit().remove(k).apply();
            else storage().edit().putString(k, value).apply();
        }

        @JavascriptInterface
        public String load(String key) {
            String k = storageKey(browser, key);
            return k == null ? null : storage().getString(k, null);
        }

        @JavascriptInterface
        public void remove(String key) {
            String k = storageKey(browser, key);
            if (k != null) storage().edit().remove(k).apply();
        }

        @JavascriptInterface
        public String keys() {
            String prefix = storageKey(browser, "");
            JSONArray out = new JSONArray();
            if (prefix == null) return out.toString();
            for (String k : storage().getAll().keySet())
                if (k.startsWith(prefix)) out.put(k.substring(prefix.length()));
            return out.toString();
        }

        @JavascriptInterface
        public void clear() {
            String prefix = storageKey(browser, "");
            if (prefix == null) return;
            SharedPreferences.Editor ed = storage().edit();
            for (String k : storage().getAll().keySet())
                if (k.startsWith(prefix)) ed.remove(k);
            ed.apply();
        }
    }

    private static final String API_VERSION = "1.0";

    private SharedPreferences storage() {
        return getSharedPreferences("windroid_games", Context.MODE_PRIVATE);
    }

    private static String storageKey(Browser b, String key) {
        if (key == null) return null;
        String url = b.url == null ? "" : b.url;
        Uri u = Uri.parse(url);
        String scheme = u.getScheme();
        String host = u.getHost();
        if (scheme == null) return null;
        String origin = scheme + "://" + (host == null ? "" : host) + (u.getPort() > 0 ? ":" + u.getPort() : "");
        return origin + "\n" + key;
    }

    private void vibrateFor(int ms) {
        try {
            Vibrator v = (Vibrator) getSystemService(Context.VIBRATOR_SERVICE);
            if (v == null || !v.hasVibrator()) return;
            if (Build.VERSION.SDK_INT >= 26) v.vibrate(VibrationEffect.createOneShot(ms, VibrationEffect.DEFAULT_AMPLITUDE));
            else v.vibrate(ms);
        } catch (Throwable ignored) {
        }
    }

    private void emit(Browser b, String detail) {
        if (b.web == null) return;
        b.web.evaluateJavascript(HOOK + ";window.__wdEmit(" + detail + ")", null);
    }

    private void refreshGame(Browser b) {
        boolean fs = b.custom != null || b.apiFullscreen;
        boolean changed = fs != b.fullscreen;
        b.fullscreen = fs;
        if (b.pad != null) b.pad.setState(b.controls, fs);
        if (changed) emit(b, "{type:'fullscreen',value:" + fs + "}");
    }

    private void exitFullscreen(Browser b) {
        b.apiFullscreen = false;
        if (b.custom != null) {
            if (b.web != null) b.web.evaluateJavascript("(function(){var d=document;if(d.exitFullscreen&&d.fullscreenElement)d.exitFullscreen();"
                    + "else if(d.webkitExitFullscreen)d.webkitExitFullscreen();})()", null);
            final Browser fb = b;
            getWindow().getDecorView().postDelayed(new Runnable() {
                @Override
                public void run() {
                    if (fb.custom != null) hideCustom(fb);
                }
            }, 250);
        }
        refreshGame(b);
    }

    private void hideCustom(Browser b) {
        View v = b.custom;
        WebChromeClient.CustomViewCallback cb = b.customCallback;
        b.custom = null;
        b.customCallback = null;
        if (v != null && b.frame != null) b.frame.removeView(v);
        if (b.web != null) b.web.setVisibility(View.VISIBLE);
        if (cb != null) {
            try {
                cb.onCustomViewHidden();
            } catch (Throwable ignored) {
            }
        }
        refreshGame(b);
    }

    private void padKey(Browser b, String key, boolean down) {
        if (b.web == null) return;
        b.web.evaluateJavascript(HOOK + ";window.__wdPad(" + JSONObject.quote(key) + "," + down + ")", null);
    }

    @Override
    @SuppressWarnings("deprecation")
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        cursor = new CursorOverlay(this);
        Window window = getWindow();
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams lp = window.getAttributes();
            lp.layoutInDisplayCutoutMode = Build.VERSION.SDK_INT >= 30
                    ? WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS
                    : WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            window.setAttributes(lp);
        }
        View decor = window.getDecorView();
        decor.setOnApplyWindowInsetsListener(new View.OnApplyWindowInsetsListener() {
            @Override
            public WindowInsets onApplyWindowInsets(View v, WindowInsets insets) {
                readInsets(insets);
                return v.onApplyWindowInsets(insets);
            }
        });
        if (Build.VERSION.SDK_INT < 30) {
            decor.setOnSystemUiVisibilityChangeListener(new View.OnSystemUiVisibilityChangeListener() {
                @Override
                public void onSystemUiVisibilityChange(int visibility) {
                    if ((visibility & View.SYSTEM_UI_FLAG_FULLSCREEN) == 0) immersive();
                }
            });
        }
        immersive();
        preferHighRefreshRate();
        sounds = new SoundFx(this);
        downloads = new Downloads(this, new Downloads.Listener() {
            @Override
            public void onFinished(boolean ok) {
                sounds.play(ok ? "notify" : "error");
            }
        });
        final String agent = defaultAgent();
        extensions = new Extensions(this, new Extensions.Host() {
            @Override
            public void download(String url, String name) {
                if (downloads != null) downloads.start(url, agent, null, null, null, name);
            }
        });
        webCache = new WebCache(this, new WebCache.Listener() {
            @Override
            public void onPolicyChanged() {
                ui(new Runnable() {
                    @Override
                    public void run() {
                        applyCachePolicy();
                    }
                });
            }
        });
        bluetooth = new BluetoothHub(this);
        bluetooth.setSounds(sounds);
        winRuntime = new WinRuntime(this);
        bluetooth.start();
        decor.postDelayed(new Runnable() {
            @Override
            public void run() {
                if (spare == null && !isFinishing()) spare = buildWebView();
            }
        }, 1500);
    }

    private String defaultAgent() {
        try {
            return WebSettings.getDefaultUserAgent(this);
        } catch (Throwable t) {
            return "";
        }
    }

    @SuppressWarnings("deprecation")
    private void preferHighRefreshRate() {
        try {
            Display display = getWindowManager().getDefaultDisplay();
            Display.Mode current = display.getMode();
            Display.Mode best = current;
            for (Display.Mode m : display.getSupportedModes()) {
                if (m.getPhysicalWidth() == current.getPhysicalWidth()
                        && m.getPhysicalHeight() == current.getPhysicalHeight()
                        && m.getRefreshRate() > best.getRefreshRate()) {
                    best = m;
                }
            }
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.preferredDisplayModeId = best.getModeId();
            lp.preferredRefreshRate = best.getRefreshRate();
            getWindow().setAttributes(lp);
        } catch (Throwable ignored) {
            return;
        }
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) immersive();
    }

    @Override
    protected void onResume() {
        super.onResume();
        immersive();
        for (Browser b : browsers.values())
            if (b.web != null) b.web.onResume();
    }

    @Override
    protected void onPause() {
        if (webCache != null) webCache.pause();
        for (Browser b : browsers.values())
            if (b.web != null) b.web.onPause();
        super.onPause();
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (bluetooth != null) bluetooth.onPermissionResult();
    }

    private static String text(byte[] b) {
        return b == null ? "" : new String(b, StandardCharsets.UTF_8);
    }

    private void ui(Runnable r) {
        runOnUiThread(r);
    }

    public byte[] sys(byte[] cmdBytes, byte[] argBytes) {
        final String cmd = text(cmdBytes);
        final String arg = text(argBytes);
        String out = "";
        try {
            out = dispatch(cmd, arg);
        } catch (Throwable t) {
            out = "";
        }
        return (out == null ? "" : out).getBytes(StandardCharsets.UTF_8);
    }

    private String dispatch(String cmd, final String arg) {
        if (cmd.startsWith("ext.")) return extensions == null ? "" : extensions.sys(cmd, arg);
        if (cmd.startsWith("cache.")) return cacheCommand(cmd, arg);
        if (cmd.equals("url.open")) {
            openExternal(arg);
            return "";
        }
        if (cmd.equals("cursor")) {
            ui(new Runnable() {
                @Override
                public void run() {
                    if (cursor == null) return;
                    cursor.fromNative(arg);
                    systemPointer(!arg.startsWith("1"));
                }
            });
            return "";
        }
        if (cmd.equals("clip.get")) return clipboardText();
        if (cmd.equals("clip.set")) {
            setClipboard(arg);
            return "";
        }
        final BluetoothHub bt = bluetooth;
        final WinRuntime rt = winRuntime;
        if (bt == null || rt == null) return "";
        switch (cmd) {
            case "bt.state":
                return bt.state();
            case "bt.devices":
                return bt.devices();
            case "bt.permission":
                ui(new Runnable() {
                    @Override
                    public void run() {
                        bt.requestPermission();
                    }
                });
                return "";
            case "bt.enable":
                ui(new Runnable() {
                    @Override
                    public void run() {
                        bt.setEnabled(arg.equals("1"));
                    }
                });
                return "";
            case "bt.scan":
                ui(new Runnable() {
                    @Override
                    public void run() {
                        bt.scan(arg.equals("1"));
                    }
                });
                return "";
            case "bt.pair":
                bt.pair(arg);
                return "";
            case "bt.unpair":
                ui(new Runnable() {
                    @Override
                    public void run() {
                        bt.unpair(arg);
                    }
                });
                return "";
            case "bt.rename":
                bt.rename(arg);
                return "";
            case "bt.settings":
                ui(new Runnable() {
                    @Override
                    public void run() {
                        bt.openSystemSettings();
                    }
                });
                return "";
            case "bt.send": {
                final String[] result = {""};
                final java.util.concurrent.CountDownLatch latch = new java.util.concurrent.CountDownLatch(1);
                ui(new Runnable() {
                    @Override
                    public void run() {
                        result[0] = bt.send(new java.io.File(arg));
                        latch.countDown();
                    }
                });
                try {
                    latch.await(3, java.util.concurrent.TimeUnit.SECONDS);
                } catch (InterruptedException ignored) {
                }
                return result[0];
            }
            case "snd.play":
                if (sounds != null) sounds.play(arg);
                return "";
            case "snd.config": {
                String[] f = arg.split("\t", -1);
                float vol = 0.8f;
                try {
                    vol = f.length > 1 ? Float.parseFloat(f[1]) : 0.8f;
                } catch (NumberFormatException ignored) {
                }
                if (sounds != null) sounds.configure(f[0].equals("1"), vol);
                return "";
            }
            case "snd.reload":
                if (sounds != null) sounds.reload();
                return "";
            case "dl.list":
                return downloads == null ? "" : downloads.list();
            case "dl.cancel":
                if (downloads != null) downloads.cancel(parseInt(arg));
                return "";
            case "dl.retry":
                if (downloads != null) downloads.retry(parseInt(arg));
                return "";
            case "dl.remove":
                if (downloads != null) downloads.remove(parseInt(arg));
                return "";
            case "dl.clear":
                if (downloads != null) downloads.clear();
                return "";
            case "lx.prepare":
                return rt.linuxPrepare();
            case "rt.status":
                return rt.status();
            case "rt.install":
                rt.install(arg);
                return "";
            case "rt.cancel":
                rt.cancelInstall();
                return "";
            case "rt.remove":
                rt.remove();
                return "";
            case "rt.reset":
                rt.resetPrefix();
                return "";
            case "exe.run": {
                String[] f = arg.split("\t", -1);
                String exe = f.length > 0 ? f[0] : "";
                String args = f.length > 1 ? f[1] : "";
                boolean gui = f.length > 2 && f[2].equals("1");
                return String.valueOf(rt.run(exe, args, gui));
            }
            case "wine.session": {
                int x = arg.indexOf('x');
                int w = x > 0 ? parseInt(arg.substring(0, x)) : 1280;
                int h = x > 0 ? parseInt(arg.substring(x + 1)) : 720;
                rt.startSession(w > 0 ? w : 1280, h > 0 ? h : 720);
                return rt.display();
            }
            case "wine.display":
                return rt.display();
            case "wine.stop":
                rt.stopSession();
                return "";
            case "wine.running":
                return String.valueOf(rt.running());
            case "wine.apps":
                return rt.apps();
            case "exe.poll":
                return rt.poll(parseInt(arg));
            case "exe.write": {
                int tab = arg.indexOf('\t');
                if (tab > 0) rt.write(parseInt(arg.substring(0, tab)), arg.substring(tab + 1));
                return "";
            }
            case "exe.kill":
                rt.kill(parseInt(arg));
                return "";
            default:
                return "";
        }
    }

    private void systemPointer(boolean show) {
        boolean hide = !show;
        if (hide == pointerHidden) return;
        pointerHidden = hide;
        try {
            getWindow().getDecorView().setPointerIcon(hide ? PointerIcon.getSystemIcon(this, PointerIcon.TYPE_NULL) : null);
        } catch (Throwable ignored) {
            return;
        }
    }

    private void openExternal(final String url) {
        if (url == null || !(url.startsWith("http://") || url.startsWith("https://"))) return;
        ui(new Runnable() {
            @Override
            public void run() {
                try {
                    Intent intent = new Intent(Intent.ACTION_VIEW, Uri.parse(url));
                    intent.addCategory(Intent.CATEGORY_BROWSABLE);
                    intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                    startActivity(intent);
                } catch (Exception ignored) {
                }
            }
        });
    }

    private String clipboardText() {
        final String[] out = {""};
        final java.util.concurrent.CountDownLatch latch = new java.util.concurrent.CountDownLatch(1);
        ui(new Runnable() {
            @Override
            public void run() {
                try {
                    android.content.ClipboardManager cm = (android.content.ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
                    android.content.ClipData clip = cm == null ? null : cm.getPrimaryClip();
                    if (clip != null && clip.getItemCount() > 0) {
                        CharSequence t = clip.getItemAt(0).coerceToText(WinDroidActivity.this);
                        if (t != null) out[0] = t.toString();
                    }
                } catch (Exception ignored) {
                }
                latch.countDown();
            }
        });
        try {
            latch.await(2, java.util.concurrent.TimeUnit.SECONDS);
        } catch (InterruptedException ignored) {
        }
        return out[0];
    }

    private void setClipboard(final String text) {
        ui(new Runnable() {
            @Override
            public void run() {
                try {
                    android.content.ClipboardManager cm = (android.content.ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
                    if (cm != null) cm.setPrimaryClip(android.content.ClipData.newPlainText("WinDroid", text));
                } catch (Exception ignored) {
                }
            }
        });
    }

    private void applyCachePolicy() {
        if (webCache == null) return;
        int m = webCache.webViewCacheMode();
        for (Browser b : browsers.values())
            if (b.web != null) b.web.getSettings().setCacheMode(m);
        if (spare != null) spare.getSettings().setCacheMode(m);
    }

    private String cacheCommand(String cmd, String arg) {
        final WebCache wc = webCache;
        if (wc == null) return "";
        switch (cmd) {
            case "cache.clearengine":
                ui(new Runnable() {
                    @Override
                    public void run() {
                        WebView w = spare;
                        for (Browser b : browsers.values())
                            if (w == null && b.web != null) w = b.web;
                        boolean temp = w == null;
                        if (temp) w = new WebView(WinDroidActivity.this);
                        w.clearCache(true);
                        if (temp) w.destroy();
                        wc.sys("cache.measure", "");
                    }
                });
                return "";
            case "cache.clearsitedata":
                ui(new Runnable() {
                    @Override
                    public void run() {
                        WebStorage.getInstance().deleteAllData();
                        CookieManager cm = CookieManager.getInstance();
                        cm.removeAllCookies(null);
                        cm.flush();
                        storage().edit().clear().apply();
                        wc.sys("cache.measure", "");
                    }
                });
                return "";
            default:
                return wc.sys(cmd, arg);
        }
    }

    private static int parseInt(String s) {
        try {
            return Integer.parseInt(s.trim());
        } catch (NumberFormatException e) {
            return -1;
        }
    }

    public void webGamepad(final int id, final int button, final boolean down) {
        final Browser b = browsers.get(id);
        if (b == null) return;
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (b.pad == null) return;
                String key = b.pad.gamepadKey(button);
                if (key != null && !key.isEmpty()) padKey(b, key, down);
                emit(b, "{type:'button',id:" + JSONObject.quote(b.pad.gamepadId(button)) + ",down:" + down + ",source:'gamepad'}");
            }
        });
    }

    @Override
    protected void onDestroy() {
        if (bluetooth != null) bluetooth.stop();
        if (winRuntime != null) winRuntime.shutdownSession();
        if (sounds != null) sounds.release();
        for (Browser b : browsers.values()) release(b);
        if (extensions != null) extensions.destroy();
        if (webCache != null) webCache.destroy();
        if (cursor != null) cursor.dismiss();
        browsers.clear();
        if (spare != null) {
            spare.destroy();
            spare = null;
        }
        super.onDestroy();
    }

    @SuppressWarnings("deprecation")
    private void immersive() {
        Window window = getWindow();
        if (Build.VERSION.SDK_INT >= 30) {
            window.setDecorFitsSystemWindows(false);
            WindowInsetsController c = window.getInsetsController();
            if (c != null) {
                c.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        } else {
            window.getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                    | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                    | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN);
        }
    }

    private void readInsets(WindowInsets insets) {
        int l = 0, t = 0, r = 0, b = 0;
        if (Build.VERSION.SDK_INT >= 28) {
            DisplayCutout cutout = insets.getDisplayCutout();
            if (cutout != null) {
                l = cutout.getSafeInsetLeft();
                t = cutout.getSafeInsetTop();
                r = cutout.getSafeInsetRight();
                b = cutout.getSafeInsetBottom();
            }
        }
        insetLeft = l;
        insetTop = t;
        insetRight = r;
        insetBottom = b;
    }

    public int[] getSafeInsets() {
        return new int[]{insetLeft, insetTop, insetRight, insetBottom};
    }

    public int webCreate() {
        final Browser b = new Browser(nextId.getAndIncrement());
        browsers.put(b.id, b);
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                setup(b);
            }
        });
        return b.id;
    }

    @SuppressLint("SetJavaScriptEnabled")
    private WebView buildWebView() {
        WebView web = new WebView(this) {
            @Override
            public PointerIcon onResolvePointerIcon(MotionEvent event, int pointerIndex) {
                if (pointerHidden) return PointerIcon.getSystemIcon(getContext(), PointerIcon.TYPE_NULL);
                return super.onResolvePointerIcon(event, pointerIndex);
            }
        };
        web.setOnHoverListener((v, event) -> {
            if (cursor != null) cursor.fromScreen(event.getRawX(), event.getRawY(), CursorOverlay.ARROW);
            return false;
        });
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setSupportZoom(true);
        s.setBuiltInZoomControls(true);
        s.setDisplayZoomControls(false);
        s.setUseWideViewPort(true);
        s.setLoadWithOverviewMode(true);
        s.setMediaPlaybackRequiresUserGesture(false);
        s.setSupportMultipleWindows(false);
        s.setMixedContentMode(WebSettings.MIXED_CONTENT_COMPATIBILITY_MODE);
        s.setOffscreenPreRaster(true);
        hideRequestedWith(s);
        CookieManager.getInstance().setAcceptCookie(true);
        CookieManager.getInstance().setAcceptThirdPartyCookies(web, true);
        web.setBackgroundColor(Color.WHITE);
        return web;
    }

    private void setup(final Browser b) {
        if (!browsers.containsKey(b.id)) return;
        WebView web = spare != null ? spare : buildWebView();
        spare = null;
        b.defaultAgent = web.getSettings().getUserAgentString();
        b.agent = b.defaultAgent == null ? "" : b.defaultAgent;
        if (webCache != null) web.getSettings().setCacheMode(webCache.webViewCacheMode());
        web.addJavascriptInterface(new PageBridge(b), "WinDroid");
        storeShim(web);
        if (extensions != null) extensions.attach(b.id, web);
        final int[] touch = new int[2];
        final WebView page = web;
        web.setOnTouchListener((v, event) -> {
            int am = event.getActionMasked();
            if (cursor != null && (am == MotionEvent.ACTION_DOWN || am == MotionEvent.ACTION_MOVE))
                cursor.fromScreen(event.getRawX(), event.getRawY(), CursorOverlay.ARROW);
            if (am == MotionEvent.ACTION_DOWN) {
                touch[0] = (int) event.getRawX();
                touch[1] = (int) event.getRawY();
            }
            return false;
        });
        web.setOnLongClickListener(v -> extensions != null && extensions.longPress(b.id, page, touch[0], touch[1]));
        web.setDownloadListener(new android.webkit.DownloadListener() {
            @Override
            public void onDownloadStart(String url, String userAgent, String contentDisposition, String mimetype, long contentLength) {
                if (downloads == null || url == null) return;
                if (url.startsWith("blob:")) {
                    WebView w = b.web;
                    if (w == null) return;
                    w.evaluateJavascript("(function(u){var n=window.__wdDlName||'';window.__wdDlName='';"
                            + "fetch(u).then(function(r){return r.blob();}).then(function(x){var f=new FileReader();"
                            + "f.onload=function(){WinDroid.saveDownload(n,f.result);};f.readAsDataURL(x);})"
                            + ".catch(function(){WinDroid.saveDownload(n,'');});})(" + JSONObject.quote(url) + ")", null);
                    return;
                }
                downloads.start(url, userAgent, contentDisposition, mimetype, b.url, null);
            }
        });
        web.setWebViewClient(new WebViewClient() {
            @Override
            public WebResourceResponse shouldInterceptRequest(WebView view, WebResourceRequest request) {
                Extensions ex = extensions;
                WebResourceResponse own = ex == null ? null : ex.intercept(b.id, request);
                if (own != null) return own;
                WebCache wc = webCache;
                return wc == null ? null : wc.intercept(request, b.agent);
            }

            @Override
            public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
                Uri uri = request.getUrl();
                String scheme = uri.getScheme() == null ? "" : uri.getScheme();
                if (scheme.equals("chrome-extension")) {
                    view.loadUrl(Extensions.convertUrl(uri.toString()));
                    return true;
                }
                if (scheme.equals("http") || scheme.equals("https") || scheme.equals("about")
                        || scheme.equals("data") || scheme.equals("javascript") || scheme.equals("blob")) {
                    if (request.isForMainFrame() && extensions != null && !request.isRedirect()) extensions.expect(b.id, uri.toString());
                    if (request.isForMainFrame() && applyAgent(b, uri.toString())) {
                        view.loadUrl(uri.toString());
                        return true;
                    }
                    return false;
                }
                try {
                    Intent intent = scheme.equals("intent")
                            ? Intent.parseUri(uri.toString(), Intent.URI_INTENT_SCHEME)
                            : new Intent(Intent.ACTION_VIEW, uri);
                    intent.addCategory(Intent.CATEGORY_BROWSABLE);
                    intent.setComponent(null);
                    startActivity(intent);
                } catch (Exception ignored) {
                    String fallback = null;
                    try {
                        fallback = Intent.parseUri(uri.toString(), Intent.URI_INTENT_SCHEME).getStringExtra("browser_fallback_url");
                    } catch (Exception ignoredToo) {
                        fallback = null;
                    }
                    if (fallback != null) view.loadUrl(fallback);
                }
                return true;
            }

            @Override
            public void onPageStarted(WebView view, String url, Bitmap favicon) {
                b.url = url == null ? "" : url;
                if (b.desktopAgent && !documentStartSupported()) view.evaluateJavascript(desktopJs(b.defaultAgent), null);
                if (url != null && url.startsWith("https://chromewebstore.google.com/unsupported") && !b.storeRetried) {
                    b.storeRetried = true;
                    applyAgent(b, url);
                    view.stopLoading();
                    view.loadUrl("https://chromewebstore.google.com/category/extensions");
                    return;
                }
                if (url != null && !isStore(url)) b.storeRetried = false;
                if (b.apiFullscreen) {
                    b.apiFullscreen = false;
                    refreshGame(b);
                }
                if (b.pad != null) b.pad.configure(null);
                b.loading = true;
                b.editable = false;
                b.sync();
                if (extensions != null) extensions.started(b.id, url);
            }

            @Override
            public void onPageCommitVisible(WebView view, String url) {
                if (extensions != null) extensions.committed(b.id);
            }

            @Override
            public void onPageFinished(WebView view, String url) {
                b.loading = false;
                b.progress = 100;
                b.sync();
                view.evaluateJavascript(HOOK, null);
                if (extensions != null) extensions.finished(b.id, url);
                if (b.parked && !b.wantVisible) scheduleCapture(b, 450);
            }

            @Override
            public void doUpdateVisitedHistory(WebView view, String url, boolean isReload) {
                b.sync();
                if (extensions != null) extensions.history(b.id, url);
            }
        });
        web.setWebChromeClient(new WebChromeClient() {
            @Override
            public void onProgressChanged(WebView view, int newProgress) {
                b.progress = newProgress;
                if (newProgress >= 80) view.evaluateJavascript(HOOK, null);
                b.sync();
            }

            @Override
            public void onReceivedTitle(WebView view, String title) {
                b.title = title == null ? "" : title;
                if (extensions != null) extensions.title(b.id, b.title);
            }

            @Override
            public void onShowCustomView(View view, CustomViewCallback callback) {
                if (b.frame == null) {
                    callback.onCustomViewHidden();
                    return;
                }
                if (b.custom != null) hideCustom(b);
                b.custom = view;
                b.customCallback = callback;
                view.setBackgroundColor(Color.BLACK);
                b.frame.addView(view, 1, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
                refreshGame(b);
            }

            @Override
            public void onHideCustomView() {
                if (b.custom != null) hideCustom(b);
            }
        });
        FrameLayout frame = new FrameLayout(this);
        frame.setBackgroundColor(Color.WHITE);
        frame.addView(web, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        GamePad pad = new GamePad(this, new GamePad.Listener() {
            @Override
            public void onKey(String key, boolean down) {
                padKey(b, key, down);
            }

            @Override
            public void onButton(String id, boolean down) {
                emit(b, "{type:'button',id:" + JSONObject.quote(id) + ",down:" + down + "}");
            }

            @Override
            public void onToggleControls() {
                b.controls = !b.controls;
                refreshGame(b);
            }

            @Override
            public void onExitFullscreen() {
                exitFullscreen(b);
            }
        });
        frame.addView(pad, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        b.pad = pad;
        PopupWindow popup = new PopupWindow(frame, 1, 1, false);
        popup.setTouchable(true);
        popup.setOutsideTouchable(false);
        popup.setClippingEnabled(false);
        popup.setAnimationStyle(0);
        popup.setInputMethodMode(PopupWindow.INPUT_METHOD_NOT_NEEDED);
        b.web = web;
        b.frame = frame;
        b.popup = popup;
    }

    private void release(Browser b) {
        if (extensions != null) extensions.detach(b.id);
        if (b.custom != null) hideCustom(b);
        if (b.popup != null && b.popup.isShowing()) b.popup.dismiss();
        if (b.web != null) {
            b.web.stopLoading();
            b.web.destroy();
        }
        b.web = null;
        b.popup = null;
        b.frame = null;
    }

    public void webDestroy(final int id) {
        final Browser b = browsers.remove(id);
        if (b == null) return;
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                release(b);
            }
        });
    }

    public void webLayout(final int id, final int x, final int y, final int w, final int h, final boolean visible) {
        final Browser b = browsers.get(id);
        if (b == null) return;
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (b.popup == null || isFinishing()) return;
                b.wantVisible = visible;
                if (visible != b.shown) {
                    b.shown = visible;
                    if (visible && extensions != null) extensions.activated(b.id);
                    if (!visible && b.pad != null) b.pad.releaseAll();
                    emit(b, visible ? "{type:'resume'}" : "{type:'pause'}");
                }
                if (visible) {
                    b.px = x;
                    b.py = y;
                    b.pw = w;
                    b.ph = h;
                    if (!b.popup.isShowing()) {
                        View anchor = getWindow().getDecorView();
                        if (anchor.getWindowToken() == null) return;
                        b.popup.setWidth(w);
                        b.popup.setHeight(h);
                        b.popup.showAtLocation(anchor, Gravity.TOP | Gravity.START, x, y);
                    } else {
                        b.popup.update(x, y, w, h);
                    }
                    b.parked = false;
                } else {
                    b.hw = Math.max(1, w);
                    b.hh = Math.max(1, h);
                    if (!b.popup.isShowing()) {
                        View anchor = getWindow().getDecorView();
                        if (anchor.getWindowToken() == null) return;
                        b.popup.setWidth(b.hw);
                        b.popup.setHeight(b.hh);
                        b.popup.showAtLocation(anchor, Gravity.TOP | Gravity.START, PARK, PARK);
                        b.parked = true;
                        b.parkW = b.hw;
                        b.parkH = b.hh;
                        scheduleCapture(b, 700);
                    } else if (b.parked) {
                        if (b.parkW == b.hw && b.parkH == b.hh) return;
                        b.popup.update(PARK, PARK, b.hw, b.hh);
                        b.parkW = b.hw;
                        b.parkH = b.hh;
                        scheduleCapture(b, 400);
                    } else if (!b.capturing) {
                        capture(b);
                    }
                }
            }
        });
    }

    private static final int PARK = -30000;

    private void park(Browser b) {
        b.capturing = false;
        if (b.popup == null || !b.popup.isShowing() || b.wantVisible) return;
        int w = b.hw > 1 ? b.hw : b.pw;
        int h = b.hh > 1 ? b.hh : b.ph;
        boolean resized = !b.parked || w != b.parkW || h != b.parkH;
        b.popup.update(PARK, PARK, w, h);
        b.parked = true;
        b.parkW = w;
        b.parkH = h;
        if (resized) scheduleCapture(b, 400);
    }

    private void scheduleCapture(final Browser b, long delay) {
        final int seq = ++b.captureSeq;
        View anchor = getWindow().getDecorView();
        anchor.postDelayed(new Runnable() {
            @Override
            public void run() {
                if (seq != b.captureSeq || isFinishing()) return;
                if (b.popup == null || !b.popup.isShowing() || !b.parked || b.wantVisible) return;
                if (b.capturing) {
                    scheduleCapture(b, 200);
                    return;
                }
                capture(b);
            }
        }, delay);
    }

    private void capture(final Browser b) {
        WebView web = b.web;
        if (web == null) {
            park(b);
            return;
        }
        if (Build.VERSION.SDK_INT >= 34 && b.frame != null) {
            b.capturing = true;
            try {
                PixelCopy.Request request = PixelCopy.Request.Builder.ofWindow(b.frame).build();
                PixelCopy.request(request, getMainExecutor(), new java.util.function.Consumer<PixelCopy.Result>() {
                    @Override
                    public void accept(PixelCopy.Result result) {
                        if (result.getStatus() == PixelCopy.SUCCESS && result.getBitmap() != null) {
                            store(b, result.getBitmap());
                        } else {
                            drawSnapshot(b);
                        }
                        park(b);
                    }
                });
                return;
            } catch (Throwable t) {
                b.capturing = false;
            }
        }
        drawSnapshot(b);
        park(b);
    }

    private void store(Browser b, Bitmap source) {
        try {
            Bitmap bmp = source.getConfig() == Bitmap.Config.ARGB_8888 ? source : source.copy(Bitmap.Config.ARGB_8888, false);
            int w = bmp.getWidth(), h = bmp.getHeight();
            if (w <= 0 || h <= 0 || (long) w * h > 8L * 1024 * 1024) return;
            int[] data = new int[w * h + 2];
            data[0] = w;
            data[1] = h;
            bmp.getPixels(data, 2, w, 0, 0, w, h);
            if (bmp != source) bmp.recycle();
            b.snapshot = data;
        } catch (Throwable ignored) {
            b.snapshot = null;
        }
    }

    private void drawSnapshot(Browser b) {
        WebView web = b.web;
        if (web == null) return;
        int w = web.getWidth(), h = web.getHeight();
        if (w <= 0 || h <= 0 || (long) w * h > 8L * 1024 * 1024) return;
        try {
            Bitmap bmp = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
            Canvas canvas = new Canvas(bmp);
            canvas.drawColor(Color.WHITE);
            web.draw(canvas);
            store(b, bmp);
            bmp.recycle();
        } catch (Throwable ignored) {
            b.snapshot = null;
        }
    }

    public int[] webSnapshot(int id) {
        Browser b = browsers.get(id);
        if (b == null) return null;
        int[] s = b.snapshot;
        b.snapshot = null;
        return s;
    }

    public void webLoad(final int id, byte[] urlBytes) {
        final Browser b = browsers.get(id);
        if (b == null) return;
        final String url = new String(urlBytes, StandardCharsets.UTF_8);
        b.url = url;
        if (extensions != null) extensions.expect(id, url);
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (b.web == null) return;
                applyAgent(b, url);
                b.web.loadUrl(url);
            }
        });
    }

    public void webAction(final int id, final int action) {
        final Browser b = browsers.get(id);
        if (b == null) return;
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                WebView web = b.web;
                if (web == null) return;
                switch (action) {
                    case 0:
                        if (web.canGoBack()) web.goBack();
                        break;
                    case 1:
                        if (web.canGoForward()) web.goForward();
                        break;
                    case 2:
                        web.reload();
                        break;
                    case 3:
                        web.stopLoading();
                        b.loading = false;
                        break;
                    case 4:
                        openInChrome(web.getUrl());
                        break;
                    case 5:
                        toggleDesktop(b);
                        break;
                    case 6:
                        b.controls = !b.controls;
                        refreshGame(b);
                        break;
                    case 7:
                        exitFullscreen(b);
                        break;
                    case 8:
                        if (b.parked && !b.wantVisible && !b.capturing && b.popup != null && b.popup.isShowing()) capture(b);
                        break;
                    default:
                        break;
                }
                b.sync();
            }
        });
    }

    private void toggleDesktop(Browser b) {
        b.desktop = !b.desktop;
        applyAgent(b, b.url);
        b.web.reload();
    }

    private String desktopTemplate;

    private String desktopJs(String agent) {
        if (desktopTemplate == null) {
            try (java.io.InputStream in = getAssets().open("web/desktop.js")) {
                java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream();
                byte[] buf = new byte[8192];
                int n;
                while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
                desktopTemplate = new String(out.toByteArray(), java.nio.charset.StandardCharsets.UTF_8);
            } catch (java.io.IOException e) {
                desktopTemplate = "";
            }
        }
        return desktopTemplate.replace("%MAJOR%", chromeMajor(agent)).replace("%FULL%", chromeFull(agent));
    }

    private static String chromeFull(String agent) {
        java.util.regex.Matcher m = java.util.regex.Pattern.compile("Chrome/([0-9][0-9.]*)").matcher(agent == null ? "" : agent);
        String v = m.find() ? m.group(1) : "131.0.0.0";
        while (v.split("\\.").length < 4) v += ".0";
        return v;
    }

    private static String chromeMajor(String agent) {
        String full = chromeFull(agent);
        int dot = full.indexOf('.');
        return dot > 0 ? full.substring(0, dot) : full;
    }

    private static String desktopAgent(String agent) {
        return "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/" + chromeMajor(agent)
                + ".0.0.0 Safari/537.36";
    }

    private static boolean documentStartSupported() {
        try {
            return androidx.webkit.WebViewFeature.isFeatureSupported(androidx.webkit.WebViewFeature.DOCUMENT_START_SCRIPT);
        } catch (Throwable t) {
            return false;
        }
    }

    private static void hideRequestedWith(WebSettings s) {
        try {
            if (androidx.webkit.WebViewFeature.isFeatureSupported(androidx.webkit.WebViewFeature.REQUESTED_WITH_HEADER_ALLOW_LIST))
                androidx.webkit.WebSettingsCompat.setRequestedWithHeaderOriginAllowList(s, java.util.Collections.<String>emptySet());
        } catch (Throwable ignored) {
            return;
        }
    }

    private void storeShim(WebView web) {
        try {
            if (!documentStartSupported()) return;
            java.util.Set<String> rules = new java.util.HashSet<>();
            rules.add("https://chromewebstore.google.com");
            rules.add("https://chrome.google.com");
            androidx.webkit.WebViewCompat.addDocumentStartJavaScript(web, desktopJs(web.getSettings().getUserAgentString()), rules);
        } catch (Throwable ignored) {
            return;
        }
    }

    private void desktopScript(Browser b, boolean on) {
        try {
            if (on && b.desktopScript == null && documentStartSupported()) {
                b.desktopScript = androidx.webkit.WebViewCompat.addDocumentStartJavaScript(b.web, desktopJs(b.defaultAgent),
                        java.util.Collections.singleton("*"));
            } else if (!on && b.desktopScript != null) {
                ((androidx.webkit.ScriptHandler) b.desktopScript).remove();
                b.desktopScript = null;
            }
        } catch (Throwable ignored) {
            return;
        }
    }

    private static boolean isStore(String url) {
        if (url == null) return false;
        return url.startsWith("https://chromewebstore.google.com") || url.startsWith("https://chrome.google.com/webstore");
    }

    private boolean applyAgent(Browser b, String url) {
        if (b.web == null) return false;
        boolean want = b.desktop || isStore(url);
        if (want == b.desktopAgent) return false;
        b.desktopAgent = want;
        WebSettings s = b.web.getSettings();
        if (want) {
            s.setUserAgentString(desktopAgent(b.defaultAgent));
        } else {
            s.setUserAgentString(null);
        }
        setAgentMetadata(s, want, b.defaultAgent);
        desktopScript(b, want);
        String now = s.getUserAgentString();
        b.agent = now == null ? "" : now;
        return true;
    }

    private static void call(Class<?> c, Object target, String name, Class<?> type, Object value) {
        try {
            c.getMethod(name, type).invoke(target, value);
        } catch (Throwable ignored) {
            return;
        }
    }

    private static void setAgentMetadata(WebSettings s, boolean desktop, String agent) {
        try {
            if (!androidx.webkit.WebViewFeature.isFeatureSupported("USER_AGENT_METADATA")) return;
            Class<?> compat = Class.forName("androidx.webkit.WebSettingsCompat");
            Class<?> meta = Class.forName("androidx.webkit.UserAgentMetadata");
            Class<?> builder = Class.forName("androidx.webkit.UserAgentMetadata$Builder");
            Object bld = builder.getConstructor().newInstance();
            if (desktop) {
                String major = chromeMajor(agent), full = chromeFull(agent);
                java.util.List<Object> brands = new java.util.ArrayList<>();
                try {
                    Class<?> bv = Class.forName("androidx.webkit.UserAgentMetadata$BrandVersion$Builder");
                    String[][] list = {{"Google Chrome", major, full}, {"Chromium", major, full}, {"Not_A Brand", "24", "24.0.0.0"}};
                    for (String[] e : list) {
                        Object vb = bv.getConstructor().newInstance();
                        call(bv, vb, "setBrand", String.class, e[0]);
                        call(bv, vb, "setMajorVersion", String.class, e[1]);
                        call(bv, vb, "setFullVersion", String.class, e[2]);
                        brands.add(bv.getMethod("build").invoke(vb));
                    }
                } catch (Throwable ignored) {
                    brands.clear();
                }
                if (!brands.isEmpty()) call(builder, bld, "setBrandVersionList", java.util.List.class, brands);
                call(builder, bld, "setFullVersion", String.class, full);
                call(builder, bld, "setMobile", boolean.class, false);
                call(builder, bld, "setPlatform", String.class, "Windows");
                call(builder, bld, "setPlatformVersion", String.class, "15.0.0");
                call(builder, bld, "setArchitecture", String.class, "x86");
                call(builder, bld, "setBitness", int.class, 64);
                call(builder, bld, "setModel", String.class, "");
                call(builder, bld, "setWow64", boolean.class, false);
            }
            Object value = builder.getMethod("build").invoke(bld);
            compat.getMethod("setUserAgentMetadata", WebSettings.class, meta).invoke(null, s, value);
        } catch (Throwable ignored) {
            return;
        }
    }

    private void openInChrome(String url) {
        if (url == null || url.isEmpty()) url = "https://www.google.com/";
        Uri uri = Uri.parse(url);
        Intent intent = new Intent(Intent.ACTION_VIEW, uri);
        Bundle extras = new Bundle();
        extras.putBinder("android.support.customtabs.extra.SESSION", null);
        intent.putExtras(extras);
        intent.putExtra("android.support.customtabs.extra.TOOLBAR_COLOR", 0xFF202020);
        intent.putExtra("android.support.customtabs.extra.SHARE_STATE", 1);
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        Intent chrome = new Intent(intent).setPackage(CHROME_PACKAGE);
        try {
            startActivity(chrome);
        } catch (Exception e) {
            try {
                startActivity(intent);
            } catch (Exception ignored) {
                return;
            }
        }
    }

    public void webText(final int id, byte[] textBytes) {
        final Browser b = browsers.get(id);
        if (b == null) return;
        final String js = "window.__wdInsert&&window.__wdInsert(" + JSONObject.quote(new String(textBytes, StandardCharsets.UTF_8)) + ")";
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (b.web != null) b.web.evaluateJavascript(js, null);
            }
        });
    }

    public void webKey(final int id, int key) {
        final Browser b = browsers.get(id);
        if (b == null) return;
        String name;
        switch (key) {
            case 1: name = "Backspace"; break;
            case 2: name = "Delete"; break;
            case 3: name = "Enter"; break;
            case 4: name = "ArrowLeft"; break;
            case 5: name = "ArrowRight"; break;
            case 6: name = "ArrowUp"; break;
            case 7: name = "ArrowDown"; break;
            case 8: name = "Home"; break;
            case 9: name = "End"; break;
            case 10: name = "Tab"; break;
            default: return;
        }
        final String js = "window.__wdKey&&window.__wdKey('" + name + "')";
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (b.web != null) b.web.evaluateJavascript(js, null);
            }
        });
    }

    public String webState(int id) {
        Browser b = browsers.get(id);
        if (b == null) return "";
        String title = b.title == null ? "" : b.title.replace('\t', ' ').replace('\n', ' ');
        String url = b.url == null ? "" : b.url.replace('\t', ' ');
        return b.progress + "\t" + (b.canBack ? 1 : 0) + "\t" + (b.canForward ? 1 : 0) + "\t" + (b.loading ? 1 : 0)
                + "\t" + (b.editable ? 1 : 0) + "\t" + (b.desktop ? 1 : 0) + "\t" + (b.fullscreen ? 1 : 0)
                + "\t" + (b.controls ? 1 : 0) + "\t" + url + "\t" + title;
    }
}
