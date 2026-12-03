package com.brenoworker.windroid;

import android.content.Context;
import android.content.SharedPreferences;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.Uri;
import android.util.LruCache;
import android.webkit.CookieManager;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.FilterInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.TimeZone;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicLong;

final class WebCache {

    interface Listener {
        void onPolicyChanged();
    }

    static final int MODE_NORMAL = 0;
    static final int MODE_PREFER = 1;
    static final int MODE_OFFLINE = 2;

    static final String[] KINDS = {"image", "script", "style", "font", "media", "data"};

    private static final long MB = 1024L * 1024L;
    private static final long YEAR = 365L * 24 * 3600 * 1000;
    private static final long MONTH = 30L * 24 * 3600 * 1000;
    private static final long WEEK = 7L * 24 * 3600 * 1000;
    private static final long DEFAULT_LIFETIME = 5L * 60 * 1000;
    private static final long MEMORY_ITEM = 96 * 1024;
    private static final int MEMORY_TOTAL = 12 * 1024 * 1024;
    private static final Set<String> SKIP_REQUEST = new HashSet<>();
    private static final Set<String> SKIP_RESPONSE = new HashSet<>();

    static {
        Collections.addAll(SKIP_REQUEST, "range", "accept-encoding", "if-none-match", "if-modified-since", "if-match",
                "if-unmodified-since", "if-range", "cookie", "host", "connection", "content-length", "x-requested-with");
        Collections.addAll(SKIP_RESPONSE, "content-encoding", "content-length", "transfer-encoding", "set-cookie", "set-cookie2",
                "connection", "keep-alive", "proxy-connection", "x-android-received-millis", "x-android-sent-millis",
                "x-android-response-source", "x-android-selected-protocol");
    }

    private static final class Entry {
        String key;
        String url;
        String host;
        String kind;
        String mime;
        String charset;
        int status;
        String reason;
        Map<String, String> headers = new LinkedHashMap<>();
        Map<String, String> vary = new HashMap<>();
        long stored;
        long expires;
        long used;
        long size;
        int hits;
        String etag;
        String modified;
    }

    private final Context context;
    private final Listener listener;
    private final File dir;
    private final SharedPreferences prefs;
    private final LinkedHashMap<String, Entry> index = new LinkedHashMap<>(256, 0.75f, true);
    private final Set<String> dirty = new HashSet<>();
    private final LruCache<String, byte[]> memory = new LruCache<String, byte[]>(MEMORY_TOTAL) {
        @Override
        protected int sizeOf(String key, byte[] value) {
            return value.length;
        }
    };
    private final ScheduledExecutorService io = Executors.newSingleThreadScheduledExecutor();
    private final AtomicLong hits = new AtomicLong();
    private final AtomicLong misses = new AtomicLong();
    private final AtomicLong revalidated = new AtomicLong();
    private final AtomicLong fallback = new AtomicLong();
    private final AtomicLong saved = new AtomicLong();
    private final AtomicLong memoryHits = new AtomicLong();
    private long total;
    private volatile boolean ready;
    private volatile boolean enabled;
    private volatile int mode;
    private volatile long limit;
    private volatile boolean online = true;
    private volatile long engineBytes = -1;
    private volatile long siteBytes = -1;
    private volatile long measuredAt;
    private volatile boolean measuring;
    private ConnectivityManager.NetworkCallback netCallback;

    WebCache(Context context, Listener listener) {
        this.context = context.getApplicationContext();
        this.listener = listener;
        dir = new File(context.getCacheDir(), "windroid-web");
        prefs = context.getSharedPreferences("windroid_cache", Context.MODE_PRIVATE);
        enabled = prefs.getBoolean("enabled", true);
        mode = prefs.getInt("mode", MODE_NORMAL);
        limit = Math.max(32, prefs.getLong("limit", 256)) * MB;
        hits.set(prefs.getLong("hits", 0));
        misses.set(prefs.getLong("misses", 0));
        revalidated.set(prefs.getLong("revalidated", 0));
        fallback.set(prefs.getLong("fallback", 0));
        saved.set(prefs.getLong("saved", 0));
        memoryHits.set(prefs.getLong("memoryHits", 0));
        run(this::load);
        io.scheduleWithFixedDelay(this::flush, 15, 15, TimeUnit.SECONDS);
        watchNetwork();
    }

    private void run(Runnable r) {
        try {
            io.execute(r);
        } catch (RuntimeException ignored) {
        }
    }

    boolean online() {
        return online;
    }

    int mode() {
        return mode;
    }

    int webViewCacheMode() {
        if (mode == MODE_OFFLINE) return android.webkit.WebSettings.LOAD_CACHE_ONLY;
        if (mode == MODE_PREFER || !online) return android.webkit.WebSettings.LOAD_CACHE_ELSE_NETWORK;
        return android.webkit.WebSettings.LOAD_DEFAULT;
    }

    void destroy() {
        try {
            ConnectivityManager cm = (ConnectivityManager) context.getSystemService(Context.CONNECTIVITY_SERVICE);
            if (cm != null && netCallback != null) cm.unregisterNetworkCallback(netCallback);
        } catch (Throwable ignored) {
        }
        run(this::flush);
        io.shutdown();
    }

    void pause() {
        run(this::flush);
    }

    private void watchNetwork() {
        try {
            ConnectivityManager cm = (ConnectivityManager) context.getSystemService(Context.CONNECTIVITY_SERVICE);
            if (cm == null) return;
            online = cm.getActiveNetwork() != null;
            netCallback = new ConnectivityManager.NetworkCallback() {
                @Override
                public void onAvailable(Network network) {
                    setOnline(true);
                }

                @Override
                public void onLost(Network network) {
                    ConnectivityManager c = (ConnectivityManager) context.getSystemService(Context.CONNECTIVITY_SERVICE);
                    setOnline(c != null && c.getActiveNetwork() != null && !network.equals(c.getActiveNetwork()));
                }
            };
            cm.registerDefaultNetworkCallback(netCallback);
        } catch (Throwable ignored) {
            online = true;
        }
    }

    private void setOnline(boolean on) {
        if (online == on) return;
        online = on;
        if (listener != null) listener.onPolicyChanged();
    }

    String sys(String cmd, String arg) {
        switch (cmd) {
            case "cache.stats":
                return stats();
            case "cache.enable":
                enabled = arg.equals("1");
                prefs.edit().putBoolean("enabled", enabled).apply();
                return "";
            case "cache.mode": {
                int m = parse(arg, MODE_NORMAL);
                if (m < MODE_NORMAL || m > MODE_OFFLINE) m = MODE_NORMAL;
                mode = m;
                prefs.edit().putInt("mode", m).apply();
                if (listener != null) listener.onPolicyChanged();
                return "";
            }
            case "cache.limit": {
                long mb = Math.max(32, Math.min(4096, parse(arg, 256)));
                limit = mb * MB;
                prefs.edit().putLong("limit", mb).apply();
                run(this::trim);
                return "";
            }
            case "cache.clear":
                run(() -> removeWhere(null, null));
                return "";
            case "cache.clearsite":
                run(() -> removeWhere(arg, null));
                return "";
            case "cache.clearkind":
                run(() -> removeWhere(null, arg));
                return "";
            case "cache.resetstats":
                hits.set(0);
                misses.set(0);
                revalidated.set(0);
                fallback.set(0);
                saved.set(0);
                memoryHits.set(0);
                run(this::flush);
                return "";
            case "cache.measure":
                measureLater(true);
                return "";
            default:
                return "";
        }
    }

    private static int parse(String s, int def) {
        try {
            return Integer.parseInt(s.trim());
        } catch (NumberFormatException e) {
            return def;
        }
    }

    private String stats() {
        measureLater(false);
        long bytes;
        int count;
        Map<String, long[]> kinds = new LinkedHashMap<>();
        for (String k : KINDS) kinds.put(k, new long[2]);
        Map<String, long[]> hosts = new HashMap<>();
        synchronized (index) {
            bytes = total;
            count = index.size();
            for (Entry e : index.values()) {
                long[] k = kinds.get(e.kind);
                if (k != null) {
                    k[0] += e.size;
                    k[1]++;
                }
                long[] h = hosts.get(e.host);
                if (h == null) hosts.put(e.host, h = new long[3]);
                h[0] += e.size;
                h[1]++;
                h[2] = Math.max(h[2], e.used);
            }
        }
        StringBuilder sb = new StringBuilder();
        sb.append("S\t").append(enabled ? 1 : 0).append('\t').append(mode).append('\t').append(limit / MB).append('\t')
                .append(online ? 1 : 0).append('\t').append(ready ? 1 : 0).append('\t').append(bytes).append('\t').append(count)
                .append('\t').append(hits.get()).append('\t').append(misses.get()).append('\t').append(revalidated.get())
                .append('\t').append(fallback.get()).append('\t').append(saved.get()).append('\t').append(engineBytes)
                .append('\t').append(siteBytes).append('\t').append(memoryHits.get()).append('\t').append(memory.size())
                .append('\n');
        for (Map.Entry<String, long[]> k : kinds.entrySet())
            sb.append("K\t").append(k.getKey()).append('\t').append(k.getValue()[0]).append('\t').append(k.getValue()[1]).append('\n');
        List<Map.Entry<String, long[]>> list = new ArrayList<>(hosts.entrySet());
        Collections.sort(list, (a, b) -> Long.compare(b.getValue()[0], a.getValue()[0]));
        long now = System.currentTimeMillis();
        for (int i = 0; i < list.size() && i < 60; i++) {
            Map.Entry<String, long[]> h = list.get(i);
            sb.append("H\t").append(h.getKey()).append('\t').append(h.getValue()[0]).append('\t').append(h.getValue()[1]).append('\t')
                    .append(Math.max(0, (now - h.getValue()[2]) / 1000)).append('\n');
        }
        return sb.toString();
    }

    private void measureLater(boolean force) {
        long now = System.currentTimeMillis();
        if (measuring || (!force && now - measuredAt < 4000)) return;
        measuring = true;
        run(() -> {
            try {
                File cache = context.getCacheDir();
                long all = size(cache);
                long own = size(dir);
                engineBytes = Math.max(0, all - own);
                File data = new File(context.getApplicationInfo().dataDir);
                siteBytes = size(new File(data, "app_webview")) + size(new File(data, "shared_prefs/windroid_games.xml"));
            } finally {
                measuredAt = System.currentTimeMillis();
                measuring = false;
            }
        });
    }

    private static long size(File f) {
        if (f == null || !f.exists()) return 0;
        if (f.isFile()) return f.length();
        long n = 0;
        File[] list = f.listFiles();
        if (list == null) return 0;
        for (File c : list) n += size(c);
        return n;
    }

    WebResourceResponse intercept(WebResourceRequest req, String agent) {
        if (!enabled || !ready || req == null) return null;
        if (!"GET".equalsIgnoreCase(req.getMethod())) return null;
        if (req.isForMainFrame()) return null;
        Uri u = req.getUrl();
        String scheme = u.getScheme();
        if (!"http".equals(scheme) && !"https".equals(scheme)) return null;
        Map<String, String> rh = req.getRequestHeaders();
        if (header(rh, "Range") != null) return null;
        String url = u.toString();
        String kind = kindOf(u, header(rh, "Accept"));
        if (kind == null) return null;
        String key = hash(url);
        Entry e;
        synchronized (index) {
            e = index.get(key);
        }
        if (e != null && !varyMatches(e, rh)) e = null;
        if (e != null && !new File(dir, e.key + ".bin").isFile()) {
            drop(e.key);
            e = null;
        }
        long now = System.currentTimeMillis();
        if (e != null && (mode == MODE_OFFLINE || !online)) {
            fallback.incrementAndGet();
            return serve(e, now);
        }
        if (e != null && (mode == MODE_PREFER || now < e.expires)) {
            hits.incrementAndGet();
            return serve(e, now);
        }
        if (mode == MODE_OFFLINE || !online) return null;
        return fetch(url, u, kind, key, e, rh, agent, now);
    }

    private WebResourceResponse fetch(String url, Uri u, String kind, String key, Entry old, Map<String, String> rh, String agent,
                                      long now) {
        HttpURLConnection c = null;
        try {
            c = (HttpURLConnection) new URL(url).openConnection();
            c.setInstanceFollowRedirects(true);
            c.setConnectTimeout(15000);
            c.setReadTimeout(30000);
            c.setUseCaches(false);
            if (rh != null) {
                for (Map.Entry<String, String> h : rh.entrySet()) {
                    if (h.getKey() == null || h.getValue() == null) continue;
                    if (SKIP_REQUEST.contains(h.getKey().toLowerCase(Locale.US))) continue;
                    c.setRequestProperty(h.getKey(), h.getValue());
                }
            }
            if (header(rh, "User-Agent") == null && agent != null && !agent.isEmpty()) c.setRequestProperty("User-Agent", agent);
            String cookie = cookies(url);
            if (cookie != null && !cookie.isEmpty()) c.setRequestProperty("Cookie", cookie);
            boolean validating = old != null && (old.etag != null || old.modified != null);
            if (validating) {
                if (old.etag != null) c.setRequestProperty("If-None-Match", old.etag);
                if (old.modified != null) c.setRequestProperty("If-Modified-Since", old.modified);
            }
            int code = c.getResponseCode();
            Map<String, String> headers = responseHeaders(c);
            storeCookies(c.getURL() != null ? c.getURL().toString() : url, c);
            if (code == 304 && old != null) {
                c.disconnect();
                refresh(old, headers, url, now);
                revalidated.incrementAndGet();
                return serve(old, now);
            }
            if (code < 200 || (code >= 300 && code < 400) || code > 599) {
                c.disconnect();
                if (old != null) {
                    fallback.incrementAndGet();
                    return serve(old, now);
                }
                return null;
            }
            if (code >= 500 && old != null) {
                c.disconnect();
                fallback.incrementAndGet();
                return serve(old, now);
            }
            misses.incrementAndGet();
            String type = c.getContentType();
            String mime = mimeOf(type, u);
            String charset = charsetOf(type);
            String reason = c.getResponseMessage();
            if (reason == null || reason.trim().isEmpty()) reason = code >= 400 ? "Error" : "OK";
            InputStream in = code >= 400 ? c.getErrorStream() : c.getInputStream();
            if (in == null) in = new ByteArrayInputStream(new byte[0]);
            long lifetime = lifetime(headers, url, now);
            long length = c.getContentLength();
            long maxItem = Math.max(MB, limit / 8);
            String varyHeader = get(headers, "Vary");
            boolean storable = code == 200 && lifetime >= 0 && (length < 0 || length <= maxItem)
                    && (varyHeader == null || !varyHeader.contains("*"));
            final HttpURLConnection conn = c;
            if (!storable) {
                return new WebResourceResponse(mime, charset, code, reason, headers, new FilterInputStream(in) {
                    @Override
                    public void close() throws IOException {
                        try {
                            super.close();
                        } finally {
                            conn.disconnect();
                        }
                    }
                });
            }
            Entry e = new Entry();
            e.key = key;
            e.url = url;
            e.host = hostOf(u);
            e.kind = kind;
            e.mime = mime;
            e.charset = charset;
            e.status = code;
            e.reason = reason;
            e.headers = headers;
            e.vary = varyValues(varyHeader, rh);
            e.stored = now;
            e.used = now;
            e.expires = now + lifetime;
            e.etag = get(headers, "ETag");
            e.modified = get(headers, "Last-Modified");
            File tmp = new File(dir, key + "." + System.nanoTime() + ".tmp");
            OutputStream out;
            try {
                if (!dir.isDirectory()) dir.mkdirs();
                out = new FileOutputStream(tmp);
            } catch (IOException io) {
                out = null;
            }
            InputStream body = out == null ? in : new Tee(in, out, tmp, e, maxItem, conn);
            return new WebResourceResponse(mime, charset, code, reason, headers, body);
        } catch (Throwable t) {
            if (c != null) c.disconnect();
            if (old != null) {
                fallback.incrementAndGet();
                return serve(old, now);
            }
            return null;
        }
    }

    private final class Tee extends FilterInputStream {
        private final OutputStream out;
        private final File tmp;
        private final Entry entry;
        private final long max;
        private final HttpURLConnection conn;
        private long written;
        private boolean broken;
        private boolean finished;

        Tee(InputStream in, OutputStream out, File tmp, Entry entry, long max, HttpURLConnection conn) {
            super(in);
            this.out = out;
            this.tmp = tmp;
            this.entry = entry;
            this.max = max;
            this.conn = conn;
        }

        @Override
        public int read() throws IOException {
            int b = super.read();
            if (b < 0) finish(true);
            else keep(new byte[]{(byte) b}, 0, 1);
            return b;
        }

        @Override
        public int read(byte[] b, int off, int len) throws IOException {
            int n;
            try {
                n = super.read(b, off, len);
            } catch (IOException ex) {
                finish(false);
                throw ex;
            }
            if (n < 0) finish(true);
            else if (n > 0) keep(b, off, n);
            return n;
        }

        @Override
        public long skip(long n) throws IOException {
            broken = true;
            return super.skip(n);
        }

        @Override
        public boolean markSupported() {
            return false;
        }

        private void keep(byte[] b, int off, int n) {
            if (broken) return;
            written += n;
            if (written > max) {
                broken = true;
                return;
            }
            try {
                out.write(b, off, n);
            } catch (IOException ex) {
                broken = true;
            }
        }

        private void finish(boolean complete) {
            if (finished) return;
            finished = true;
            try {
                out.close();
            } catch (IOException ex) {
                broken = true;
            }
            if (complete && !broken) {
                entry.size = written;
                run(() -> commit(entry, tmp));
            } else {
                tmp.delete();
            }
        }

        @Override
        public void close() throws IOException {
            try {
                finish(false);
                super.close();
            } finally {
                conn.disconnect();
            }
        }
    }

    private void commit(Entry e, File tmp) {
        File body = new File(dir, e.key + ".bin");
        memory.remove(e.key);
        if (body.exists()) body.delete();
        if (!tmp.renameTo(body)) {
            tmp.delete();
            return;
        }
        if (!writeMeta(e)) {
            body.delete();
            return;
        }
        synchronized (index) {
            Entry prev = index.put(e.key, e);
            if (prev != null) total -= prev.size;
            total += e.size;
            dirty.remove(e.key);
        }
        trim();
    }

    private void refresh(Entry e, Map<String, String> fresh, String url, long now) {
        synchronized (index) {
            for (String name : new String[]{"Cache-Control", "Expires", "Date", "ETag", "Last-Modified", "Age"}) {
                String v = get(fresh, name);
                if (v != null) put(e.headers, name, v);
            }
            long life = lifetime(e.headers, url, now);
            e.expires = now + Math.max(0, life);
            String etag = get(fresh, "ETag");
            if (etag != null) e.etag = etag;
            String lm = get(fresh, "Last-Modified");
            if (lm != null) e.modified = lm;
            dirty.add(e.key);
        }
    }

    private WebResourceResponse serve(Entry e, long now) {
        InputStream in = null;
        byte[] bytes = memory.get(e.key);
        File body = new File(dir, e.key + ".bin");
        if (bytes != null) {
            memoryHits.incrementAndGet();
            in = new ByteArrayInputStream(bytes);
        } else {
            try {
                if (e.size <= MEMORY_ITEM) {
                    bytes = readAll(body, (int) e.size);
                    memory.put(e.key, bytes);
                    in = new ByteArrayInputStream(bytes);
                } else {
                    in = new FileInputStream(body);
                }
            } catch (IOException ex) {
                drop(e.key);
                return null;
            }
        }
        Map<String, String> headers;
        synchronized (index) {
            Entry live = index.get(e.key);
            if (live != null) {
                live.used = now;
                live.hits++;
                dirty.add(live.key);
            }
            headers = new LinkedHashMap<>(e.headers);
        }
        saved.addAndGet(e.size);
        put(headers, "X-WinDroid-Cache", "HIT");
        return new WebResourceResponse(e.mime, e.charset, e.status, e.reason == null || e.reason.isEmpty() ? "OK" : e.reason,
                headers, in);
    }

    private static byte[] readAll(File f, int expected) throws IOException {
        try (FileInputStream in = new FileInputStream(f)) {
            byte[] buf = new byte[Math.max(0, expected)];
            int off = 0;
            while (off < buf.length) {
                int n = in.read(buf, off, buf.length - off);
                if (n < 0) break;
                off += n;
            }
            if (off != buf.length) throw new IOException("short");
            return buf;
        }
    }

    private void trim() {
        List<String> victims = new ArrayList<>();
        synchronized (index) {
            Iterator<Map.Entry<String, Entry>> it = index.entrySet().iterator();
            while (total > limit && it.hasNext()) {
                Entry e = it.next().getValue();
                it.remove();
                total -= e.size;
                dirty.remove(e.key);
                victims.add(e.key);
            }
        }
        for (String k : victims) deleteFiles(k);
    }

    private void drop(String key) {
        synchronized (index) {
            Entry e = index.remove(key);
            if (e != null) total -= e.size;
            dirty.remove(key);
        }
        run(() -> deleteFiles(key));
    }

    private void deleteFiles(String key) {
        memory.remove(key);
        new File(dir, key + ".bin").delete();
        new File(dir, key + ".meta").delete();
    }

    private void removeWhere(String host, String kind) {
        List<String> victims = new ArrayList<>();
        synchronized (index) {
            Iterator<Map.Entry<String, Entry>> it = index.entrySet().iterator();
            while (it.hasNext()) {
                Entry e = it.next().getValue();
                if (host != null && !host.equals(e.host)) continue;
                if (kind != null && !kind.equals(e.kind)) continue;
                it.remove();
                total -= e.size;
                dirty.remove(e.key);
                victims.add(e.key);
            }
        }
        for (String k : victims) deleteFiles(k);
        if (host == null && kind == null) {
            memory.evictAll();
            File[] list = dir.listFiles();
            if (list != null) for (File f : list) f.delete();
        }
        measureLater(true);
    }

    private void load() {
        try {
            if (!dir.isDirectory()) dir.mkdirs();
            File[] list = dir.listFiles();
            List<Entry> found = new ArrayList<>();
            Set<String> bodies = new HashSet<>();
            if (list != null) {
                for (File f : list) {
                    String n = f.getName();
                    if (n.endsWith(".tmp")) {
                        f.delete();
                    } else if (n.endsWith(".bin")) {
                        bodies.add(n.substring(0, n.length() - 4));
                    }
                }
                for (File f : list) {
                    String n = f.getName();
                    if (!n.endsWith(".meta")) continue;
                    String key = n.substring(0, n.length() - 5);
                    Entry e = readMeta(f);
                    File body = new File(dir, key + ".bin");
                    if (e == null || !bodies.contains(key) || body.length() != e.size) {
                        f.delete();
                        body.delete();
                        continue;
                    }
                    e.key = key;
                    bodies.remove(key);
                    found.add(e);
                }
                for (String orphan : bodies) new File(dir, orphan + ".bin").delete();
            }
            Collections.sort(found, (a, b) -> Long.compare(a.used, b.used));
            synchronized (index) {
                for (Entry e : found) {
                    index.put(e.key, e);
                    total += e.size;
                }
            }
            trim();
        } catch (Throwable ignored) {
        } finally {
            ready = true;
        }
    }

    private void flush() {
        List<Entry> work = new ArrayList<>();
        synchronized (index) {
            for (String k : dirty) {
                Entry e = index.get(k);
                if (e != null) work.add(e);
            }
            dirty.clear();
        }
        for (Entry e : work) writeMeta(e);
        prefs.edit().putLong("hits", hits.get()).putLong("misses", misses.get()).putLong("revalidated", revalidated.get())
                .putLong("fallback", fallback.get()).putLong("saved", saved.get()).putLong("memoryHits", memoryHits.get()).apply();
    }

    private boolean writeMeta(Entry e) {
        JSONObject o = new JSONObject();
        try {
            o.put("url", e.url);
            o.put("host", e.host);
            o.put("kind", e.kind);
            o.put("mime", e.mime);
            o.put("charset", e.charset == null ? "" : e.charset);
            o.put("status", e.status);
            o.put("reason", e.reason);
            o.put("stored", e.stored);
            o.put("expires", e.expires);
            o.put("used", e.used);
            o.put("size", e.size);
            o.put("hits", e.hits);
            if (e.etag != null) o.put("etag", e.etag);
            if (e.modified != null) o.put("modified", e.modified);
            JSONArray hs = new JSONArray();
            synchronized (index) {
                for (Map.Entry<String, String> h : e.headers.entrySet()) hs.put(new JSONArray().put(h.getKey()).put(h.getValue()));
            }
            o.put("headers", hs);
            o.put("vary", new JSONObject(e.vary));
        } catch (Exception ex) {
            return false;
        }
        File meta = new File(dir, e.key + ".meta");
        File tmp = new File(dir, e.key + ".meta." + System.nanoTime() + ".tmp");
        try (FileOutputStream out = new FileOutputStream(tmp)) {
            out.write(o.toString().getBytes(StandardCharsets.UTF_8));
        } catch (IOException ex) {
            tmp.delete();
            return false;
        }
        if (!tmp.renameTo(meta)) {
            tmp.delete();
            return false;
        }
        return true;
    }

    private static Entry readMeta(File f) {
        try {
            byte[] raw = readAll(f, (int) f.length());
            JSONObject o = new JSONObject(new String(raw, StandardCharsets.UTF_8));
            Entry e = new Entry();
            e.url = o.getString("url");
            e.host = o.optString("host", "");
            e.kind = o.optString("kind", "data");
            e.mime = o.optString("mime", "application/octet-stream");
            String cs = o.optString("charset", "");
            e.charset = cs.isEmpty() ? null : cs;
            e.status = o.optInt("status", 200);
            e.reason = o.optString("reason", "OK");
            e.stored = o.optLong("stored");
            e.expires = o.optLong("expires");
            e.used = o.optLong("used");
            e.size = o.optLong("size");
            e.hits = o.optInt("hits");
            e.etag = o.has("etag") ? o.getString("etag") : null;
            e.modified = o.has("modified") ? o.getString("modified") : null;
            JSONArray hs = o.optJSONArray("headers");
            if (hs != null) {
                for (int i = 0; i < hs.length(); i++) {
                    JSONArray p = hs.optJSONArray(i);
                    if (p != null && p.length() == 2) e.headers.put(p.getString(0), p.getString(1));
                }
            }
            JSONObject v = o.optJSONObject("vary");
            if (v != null) {
                Iterator<String> keys = v.keys();
                while (keys.hasNext()) {
                    String k = keys.next();
                    e.vary.put(k, v.getString(k));
                }
            }
            return e;
        } catch (Exception ex) {
            return null;
        }
    }

    private static Map<String, String> responseHeaders(HttpURLConnection c) {
        Map<String, String> out = new LinkedHashMap<>();
        Map<String, List<String>> fields = c.getHeaderFields();
        if (fields == null) return out;
        for (Map.Entry<String, List<String>> f : fields.entrySet()) {
            String name = f.getKey();
            if (name == null || f.getValue() == null || f.getValue().isEmpty()) continue;
            if (SKIP_RESPONSE.contains(name.toLowerCase(Locale.US))) continue;
            StringBuilder v = new StringBuilder();
            for (String s : f.getValue()) {
                if (s == null) continue;
                if (v.length() > 0) v.append(", ");
                v.append(s);
            }
            out.put(name, v.toString());
        }
        return out;
    }

    private static String cookies(String url) {
        try {
            return CookieManager.getInstance().getCookie(url);
        } catch (Throwable t) {
            return null;
        }
    }

    private static void storeCookies(String url, HttpURLConnection c) {
        try {
            Map<String, List<String>> fields = c.getHeaderFields();
            if (fields == null) return;
            CookieManager cm = null;
            for (Map.Entry<String, List<String>> f : fields.entrySet()) {
                if (f.getKey() == null || !f.getKey().equalsIgnoreCase("Set-Cookie") || f.getValue() == null) continue;
                if (cm == null) cm = CookieManager.getInstance();
                for (String v : f.getValue()) if (v != null) cm.setCookie(url, v);
            }
        } catch (Throwable ignored) {
        }
    }

    private static boolean varyMatches(Entry e, Map<String, String> rh) {
        for (Map.Entry<String, String> v : e.vary.entrySet()) {
            String now = header(rh, v.getKey());
            if (!v.getValue().equals(now == null ? "" : now)) return false;
        }
        return true;
    }

    private static Map<String, String> varyValues(String vary, Map<String, String> rh) {
        Map<String, String> out = new HashMap<>();
        if (vary == null) return out;
        for (String part : vary.split(",")) {
            String name = part.trim();
            if (name.isEmpty() || name.equalsIgnoreCase("Accept-Encoding")) continue;
            String v = header(rh, name);
            out.put(name, v == null ? "" : v);
        }
        return out;
    }

    private static long lifetime(Map<String, String> h, String url, long now) {
        String cc = get(h, "Cache-Control");
        cc = cc == null ? "" : cc.toLowerCase(Locale.US);
        if (cc.contains("no-store")) return -1;
        if (cc.contains("immutable")) return YEAR;
        if (cc.contains("no-cache")) return 0;
        long maxAge = directive(cc, "s-maxage");
        if (maxAge < 0) maxAge = directive(cc, "max-age");
        long age = 0;
        String ageH = get(h, "Age");
        if (ageH != null) {
            try {
                age = Long.parseLong(ageH.trim()) * 1000;
            } catch (NumberFormatException ignored) {
                age = 0;
            }
        }
        if (maxAge >= 0) return Math.max(0, maxAge * 1000 - age);
        long date = date(get(h, "Date"));
        if (date <= 0) date = now;
        long expires = date(get(h, "Expires"));
        if (get(h, "Expires") != null) return Math.max(0, expires - date);
        if (versioned(url)) return MONTH;
        long lm = date(get(h, "Last-Modified"));
        if (lm > 0 && date > lm) return Math.min(WEEK, (date - lm) / 10);
        return DEFAULT_LIFETIME;
    }

    private static long directive(String cc, String name) {
        int i = 0;
        while ((i = cc.indexOf(name, i)) >= 0) {
            boolean start = i == 0 || cc.charAt(i - 1) == ',' || cc.charAt(i - 1) == ' ';
            int eq = i + name.length();
            if (start && eq < cc.length() && cc.charAt(eq) == '=') {
                int end = eq + 1;
                while (end < cc.length() && Character.isDigit(cc.charAt(end))) end++;
                try {
                    return Long.parseLong(cc.substring(eq + 1, end));
                } catch (NumberFormatException e) {
                    return -1;
                }
            }
            i = eq;
        }
        return -1;
    }

    private static long date(String v) {
        if (v == null) return -1;
        String[] patterns = {"EEE, dd MMM yyyy HH:mm:ss zzz", "EEEE, dd-MMM-yy HH:mm:ss zzz", "EEE MMM d HH:mm:ss yyyy"};
        for (String p : patterns) {
            try {
                SimpleDateFormat f = new SimpleDateFormat(p, Locale.US);
                f.setTimeZone(TimeZone.getTimeZone("GMT"));
                java.util.Date d = f.parse(v.trim());
                if (d != null) return d.getTime();
            } catch (Exception ignored) {
            }
        }
        return 0;
    }

    static boolean versioned(String url) {
        Uri u = Uri.parse(url);
        for (String name : new String[]{"v", "ver", "version", "hash", "rev", "build"}) {
            String q;
            try {
                q = u.getQueryParameter(name);
            } catch (Exception e) {
                q = null;
            }
            if (q != null && !q.isEmpty()) return true;
        }
        String path = u.getLastPathSegment();
        if (path == null) return false;
        int dot = path.lastIndexOf('.');
        if (dot <= 0) return false;
        String stem = path.substring(0, dot);
        for (String part : stem.split("[._-]")) {
            if (part.length() < 8) continue;
            boolean digit = false, letter = false, clean = true;
            for (int i = 0; i < part.length(); i++) {
                char ch = part.charAt(i);
                if (Character.isDigit(ch)) digit = true;
                else if (Character.isLetter(ch)) letter = true;
                else clean = false;
            }
            if (clean && digit && letter) return true;
            if (clean && digit && part.length() >= 10) return true;
        }
        return false;
    }

    private static String kindOf(Uri u, String accept) {
        String path = u.getPath();
        String ext = "";
        if (path != null) {
            int slash = path.lastIndexOf('/');
            int dot = path.lastIndexOf('.');
            if (dot > slash) ext = path.substring(dot + 1).toLowerCase(Locale.US);
        }
        switch (ext) {
            case "png": case "jpg": case "jpeg": case "gif": case "webp": case "avif": case "svg": case "ico": case "bmp":
                return "image";
            case "js": case "mjs":
                return "script";
            case "css":
                return "style";
            case "woff": case "woff2": case "ttf": case "otf": case "eot":
                return "font";
            case "mp3": case "ogg": case "oga": case "wav": case "m4a": case "opus": case "flac": case "aac": case "weba":
                return "media";
            case "wasm": case "data": case "unityweb": case "pck": case "glb": case "gltf": case "atlas": case "fnt":
            case "ktx": case "ktx2": case "basis": case "bin": case "pak":
                return "data";
            case "json": case "xml": case "txt":
                return u.getQuery() == null ? "data" : null;
            default:
                break;
        }
        if (accept == null) return null;
        String a = accept.toLowerCase(Locale.US);
        if (a.startsWith("image/")) return "image";
        if (a.startsWith("text/css")) return "style";
        if (a.startsWith("font/") || a.contains("application/font")) return "font";
        return null;
    }

    private static String mimeOf(String type, Uri u) {
        if (type != null) {
            int semi = type.indexOf(';');
            String m = (semi < 0 ? type : type.substring(0, semi)).trim();
            if (!m.isEmpty()) return m;
        }
        String path = u.getPath() == null ? "" : u.getPath().toLowerCase(Locale.US);
        String guess = android.webkit.MimeTypeMap.getSingleton()
                .getMimeTypeFromExtension(android.webkit.MimeTypeMap.getFileExtensionFromUrl(path));
        if (path.endsWith(".wasm")) return "application/wasm";
        if (path.endsWith(".js") || path.endsWith(".mjs")) return "text/javascript";
        return guess != null ? guess : "application/octet-stream";
    }

    private static String charsetOf(String type) {
        if (type == null) return null;
        for (String part : type.split(";")) {
            String p = part.trim();
            if (p.toLowerCase(Locale.US).startsWith("charset=")) {
                String cs = p.substring(8).trim();
                if (cs.startsWith("\"") && cs.endsWith("\"") && cs.length() >= 2) cs = cs.substring(1, cs.length() - 1);
                return cs.isEmpty() ? null : cs;
            }
        }
        return null;
    }

    private static String hostOf(Uri u) {
        String h = u.getHost();
        if (h == null) return "";
        h = h.toLowerCase(Locale.US);
        return h.startsWith("www.") ? h.substring(4) : h;
    }

    private static String header(Map<String, String> h, String name) {
        return get(h, name);
    }

    private static String get(Map<String, String> h, String name) {
        if (h == null) return null;
        for (Map.Entry<String, String> e : h.entrySet()) {
            if (e.getKey() != null && e.getKey().equalsIgnoreCase(name)) return e.getValue();
        }
        return null;
    }

    private static void put(Map<String, String> h, String name, String value) {
        Iterator<Map.Entry<String, String>> it = h.entrySet().iterator();
        while (it.hasNext()) {
            Map.Entry<String, String> e = it.next();
            if (e.getKey() != null && e.getKey().equalsIgnoreCase(name)) it.remove();
        }
        h.put(name, value);
    }

    private static String hash(String url) {
        try {
            MessageDigest md = MessageDigest.getInstance("SHA-1");
            byte[] d = md.digest(url.getBytes(StandardCharsets.UTF_8));
            StringBuilder sb = new StringBuilder(d.length * 2);
            for (byte b : d) sb.append(String.format(Locale.US, "%02x", b & 0xff));
            return sb.toString();
        } catch (Exception e) {
            return Integer.toHexString(url.hashCode()) + Integer.toHexString(url.length());
        }
    }
}
