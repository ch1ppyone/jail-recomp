package dev.ch1ppy.jail;

import android.content.Context;
import android.net.Uri;
import java.io.*;
import java.net.URL;
import java.nio.file.Files;
import java.security.MessageDigest;
import java.util.HashSet;
import java.util.Locale;
import java.util.regex.Pattern;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import javax.net.ssl.HttpsURLConnection;

/** The same pinned archive as desktop. Android decodes WebP at texture upload time. */
final class HybridHd {
    static final String ZIP = "JAIL-Hybrid-HD-4x-v1.zip";
    private static final String URL_PREFIX = "https://github.com/ch1ppyone/jail-recomp/releases/download/hd-4x-v1/";
    private static final String HASH = "b66c4969e7e94264cb9a99875d9c3b755ace4643c22b459fd83b732c194e9d82";
    private static final long SIZE = 653827266L;
    private static final Pattern TEXTURE = Pattern.compile("(background|character|scene|effect|interface)/([A-F0-9]{16})\\.webp");
    private final Context app;
    final File pack;
    private final File stage, archive;
    volatile boolean cancelled;

    HybridHd(Context context) {
        app = context.getApplicationContext();
        File base = app.getFilesDir();
        pack = new File(base,"JAIL-Hybrid-HD");
        stage = new File(base,".hd-install");
        archive = new File(base,".hd-download");
    }

    boolean installed() { return new File(pack,"manifest.csv").isFile(); }
    boolean enabled() { return installed() && app.getSharedPreferences("hybrid",0).getBoolean("enabled",true); }
    void enable(boolean on) { app.getSharedPreferences("hybrid",0).edit().putBoolean("enabled",on).apply(); }

    private static void clear(File dir) throws IOException {
        File[] children = dir.listFiles();
        if (children != null) for (File child : children) clear(child);
        Files.deleteIfExists(dir.toPath());
    }

    void remove() throws IOException {
        clear(stage);
        if (!pack.renameTo(stage)) throw new IOException("Unable to remove the pack.");
        clear(stage);
    }

    interface Progress { void update(int percent, String message); }

    private void check() throws InterruptedIOException {
        if (cancelled) throw new InterruptedIOException("Cancelled");
    }

    void install(Uri uri, Progress progress) throws Exception {
        if (pack.exists()) throw new IOException("Pack already installed.");
        clear(stage);
        clear(archive);
        if (app.getFilesDir().getUsableSpace() < 1_500_000_000L)
            throw new IOException("Free at least 1.5 GB before installing.");
        HttpsURLConnection http = null;
        byte[] buffer = new byte[128 * 1024];
        try {
            if (uri == null) {
                http = (HttpsURLConnection)new URL(URL_PREFIX + ZIP).openConnection();
                http.setConnectTimeout(15000);
                http.setReadTimeout(20000);
                http.setRequestProperty("Accept-Encoding", "identity");
                int code = http.getResponseCode();
                if (code != 200 || !"https".equals(http.getURL().getProtocol()))
                    throw new IOException("GitHub returned HTTP " + code + ". Try Import ZIP.");
            }
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            try (InputStream input = http != null ? http.getInputStream() : app.getContentResolver().openInputStream(uri);
                 OutputStream out = new FileOutputStream(archive)) {
                if (input == null) throw new IOException("Cannot read the selected ZIP.");
                long total = 0;
                int last = -1;
                for (int n; (n = input.read(buffer)) != -1;) {
                    check();
                    total += n;
                    if (total > SIZE) throw new IOException("Unexpected ZIP size.");
                    digest.update(buffer,0,n);
                    out.write(buffer,0,n);
                    int percent = (int)(total * 75 / SIZE);
                    if (percent != last) {
                        last = percent;
                        progress.update(percent, (uri == null ? "Downloading" : "Importing") + "   /   " + total/1000000 + " of 654 MB");
                    }
                }
            }
            StringBuilder hash = new StringBuilder();
            for (byte b : digest.digest()) hash.append(String.format(Locale.ROOT,"%02x",b & 255));
            if (archive.length() != SIZE || !HASH.equals(hash.toString()))
                throw new IOException("Verification failed. Select the original " + ZIP);
            Files.createDirectory(stage.toPath());
            HashSet<String> hashes = new HashSet<>();
            try (ZipFile zip = new ZipFile(archive)) {
                java.util.Enumeration<? extends ZipEntry> entries = zip.entries();
                while (entries.hasMoreElements()) {
                    check();
                    ZipEntry e = entries.nextElement();
                    String name = e.getName();
                    if (!name.equals("manifest.csv")) {
                        java.util.regex.Matcher m = TEXTURE.matcher(name);
                        if (!m.matches() || !hashes.add(m.group(2))) throw new IOException("Unexpected texture.");
                    }
                    File file = new File(stage,name);
                    Files.createDirectories(file.getParentFile().toPath());
                    try (InputStream in = zip.getInputStream(e);
                         OutputStream out = new FileOutputStream(file)) {
                        for (int n; (n = in.read(buffer)) != -1;) out.write(buffer,0,n);
                    }
                    if (hashes.size()%24 == 0)
                        progress.update(75 + hashes.size()/96, "Installing   /   " + hashes.size() + " of 2,396 textures");
                }
            }
            check();
            if (hashes.size() != 2396 || !new File(stage,"manifest.csv").isFile() || !stage.renameTo(pack))
                throw new IOException("Could not finish texture installation.");
            enable(true);
        } finally {
            if (http != null) http.disconnect();
            clear(archive);
            clear(stage);
        }
    }
}
