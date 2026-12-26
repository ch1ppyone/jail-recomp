package dev.ch1ppy.jail;

import android.app.Activity;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.StatFs;
import android.provider.OpenableColumns;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.view.Gravity;
import android.content.SharedPreferences;
import android.content.res.ColorStateList;
import android.graphics.drawable.RippleDrawable;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.Locale;
import java.util.Map;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * Installer and service screen. The first run imports the user's PKG, firmware
 * and licence and prepares the game data on the device. Once the data is ready
 * the same screen becomes a small service menu: launch, reinstall (keeping
 * saves) and share the runtime log for support.
 */
public class MainActivity extends Activity {
    private static final int PICK = 100, PICK_HD = 101, PICK_LANGUAGE = 102;
    private static final String[] CODES = {"jp","ru","en","pt-br","es","fr","de","it","zh-cn","ko"};
    private static final String[] LANGUAGES = {"日本語","Русский","English","Português (Brasil)",
            "Español","Français","Deutsch","Italiano","简体中文","한국어"};
    private int pendingLanguage;
    private HybridHd hd;
    private boolean hdPage;
    /* Runtime modules and generated game image are shipped with the APK. */
    private static final String[] BUNDLED_MODULES = {
            "libc.img", "libgxm_es4.img", "libgpu_es4.img", "libfios2.img",
            "libpvf.img", "libult.img", "libSceFt2.img"
    };
    private static final String[] KEYS = {"pkg", "firmware", "work"};
    interface Status { void set(String text); }

    private final Map<String, Button> buttons = new HashMap<>();
    private final Map<String, String> labels = new HashMap<>();
    private final Map<String, Uri> pending = new HashMap<>();
    private final ExecutorService copyExecutor = Executors.newSingleThreadExecutor();
    private TextView status;
    private int picking;
    private boolean reinstall, controls;
    private boolean busy;

    private GradientDrawable buttonBackground(int fill, int stroke) {
        GradientDrawable d = new GradientDrawable(); d.setColor(fill); d.setStroke(1, stroke); d.setCornerRadius(dp(10)); return d;
    }

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        hd = new HybridHd(this);
        try {
            Assets.installBundledModules(this);
            Assets.installBundledGameImage(this);
        } catch (Exception e) {
            showPicker(false);
            status.setText("Included runtime files could not be installed: " + e.getMessage());
            return;
        }
        if (Assets.valid(this)) {
            int index=state == null ? 0 : state.getInt("pendingLanguage");
            if (index>0 && index<CODES.length) showLanguage(index,"");
            else showService();
        } else {
            showPicker(false);
            if (Assets.canAutoInstall(this)) startAutoInstall();
        }
    }

    @Override protected void onSaveInstanceState(Bundle state) {
        super.onSaveInstanceState(state);
        state.putInt("pendingLanguage",pendingLanguage);
    }

    @Override protected void onResume() {
        super.onResume();
        /* Returning from the game (or from the background) refreshes the free
           space figure and the service state. */
        if (!busy && !hdPage && pendingLanguage==0 && !controls && !reinstall && status != null && Assets.valid(this)) showService();
    }

    @Override public void onBackPressed() {
        if (busy) return;
        if (controls || reinstall || hdPage || pendingLanguage!=0) showService();
        else super.onBackPressed();
    }

    private static final String PREFS = "touch";
    private static final String[] MODES = {"on", "auto", "off"};
    private static final int[] SIZES = {85, 100, 110};
    private int dp(int value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    private TextView text(LinearLayout parent, String copy, int size, int color, boolean bold) {
        TextView view = new TextView(this);
        view.setText(copy);
        view.setTextSize(size);
        view.setTextColor(color);
        view.setTypeface(Typeface.create("sans-serif", bold ? Typeface.BOLD : Typeface.NORMAL));
        parent.addView(view);
        return view;
    }

    private LinearLayout base(String title) {
        LinearLayout row = new LinearLayout(this);
        row.setBackgroundColor(0xff0c0d13);
        row.setFitsSystemWindows(true);
        FrameLayout hero = new FrameLayout(this);
        row.addView(hero, new LinearLayout.LayoutParams(0, -1, 0.41f));
        hero.setBackground(new GradientDrawable(GradientDrawable.Orientation.TL_BR,
                new int[]{0xff121626,0xff351121,0xff980e30}));
        ImageView art = new ImageView(this);
        art.setImageResource(R.drawable.jail_hero);
        art.setScaleType(ImageView.ScaleType.CENTER_CROP);
        hero.addView(art, new FrameLayout.LayoutParams(-1,-1));
        LinearLayout brand = new LinearLayout(this);
        brand.setOrientation(LinearLayout.VERTICAL);
        brand.setGravity(Gravity.BOTTOM);
        brand.setPadding(dp(26),0,dp(8),dp(26));
        brand.setBackground(new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{0x00000000,0x00000000,0x06080a10,0xdf080910,0xff080910}));
        text(brand,"TOKYO GHOUL",14,Color.WHITE,true).setLetterSpacing(.18f);
        TextView logo = text(brand,"JAIL",60,Color.WHITE,true);
        logo.setIncludeFontPadding(false);
        logo.setTypeface(Typeface.create("sans-serif-black",Typeface.NORMAL));
        text(brand,"RECOMPILED",12,0xffff395e,true).setLetterSpacing(.3f);
        hero.addView(brand,new FrameLayout.LayoutParams(-1,-1));
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        row.addView(scroll,new LinearLayout.LayoutParams(0,-1,.59f));
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER_VERTICAL);
        root.setPadding(dp(26),dp(16),dp(26),dp(16));
        text(root,title,23,Color.WHITE,true).setPadding(0,0,0,dp(5));
        scroll.addView(root);
        setContentView(row);
        return root;
    }

    private TextView hint(LinearLayout root, String copy) {
        return text(root,copy,14,0xffb7bac8,false);
    }

    private void style(Button b, boolean active) {
        b.setAllCaps(false);
        b.setTextSize(14);
        b.setTypeface(Typeface.DEFAULT_BOLD);
        b.setTextColor(active ? Color.WHITE : 0xffe6e7ef);
        b.setPadding(dp(9),dp(7),dp(9),dp(7));
        b.setMinHeight(dp(48));
        b.setMinimumHeight(dp(48));
        b.setBackground(new RippleDrawable(ColorStateList.valueOf(0x44ffffff),
                buttonBackground(active ? 0xffd81640 : 0xff1a1c26, active ? 0xfff13259 : 0xff383a48),null));
    }

    private Button action(LinearLayout root, String title, boolean active) {
        Button b = new Button(this);
        b.setText(title);
        style(b,active);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1,-2);
        lp.topMargin = dp(10);
        if (root.getOrientation()==LinearLayout.HORIZONTAL) {
            lp.width=0; lp.weight=1;
            if (root.getChildCount()>0) lp.leftMargin=dp(8);
        }
        root.addView(b,lp);
        return b;
    }

    private Button primary(LinearLayout root,String label) { return action(root,label,true); }
    private Button secondary(LinearLayout root,String label) { return action(root,label,false); }

    private LinearLayout line(LinearLayout root) {
        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        root.addView(row,new LinearLayout.LayoutParams(-1,-2));
        return row;
    }

    private void options(LinearLayout root,String key,String title,String[] names,int fallback) {
        SharedPreferences prefs=getSharedPreferences(PREFS,MODE_PRIVATE);
        text(root,title,13,0xffc7c9d5,true).setPadding(0,dp(15),0,0);
        LinearLayout row=line(root);
        for(int i=0;i<names.length;i++) {
            final int choice=i;
            Button b=action(row,names[i],prefs.getInt(key,fallback)==i);
            b.setSelected(prefs.getInt(key,fallback)==i);
            b.setOnClickListener(v -> {
                prefs.edit().putInt(key,choice).apply();
                for(int j=0;j<row.getChildCount();j++) {
                    Button item=(Button)row.getChildAt(j);
                    style(item,j==choice);
                    item.setSelected(j==choice);
                }
            });
        }
    }

    private void showControls() {
        controls=true;
        LinearLayout root=base("Touch controls");
        hint(root,"A gamepad hides touch controls and side panels. Disconnect to restore your layout.");
        options(root,"mode","Visibility",new String[]{"Auto","On tap","Off"},0);
        options(root,"size","Button and stick size",new String[]{"85%","100%","110%"},1);
        options(root,"layout","Position",new String[]{"Over game","Side panels"},0);
        primary(root,"Done").setOnClickListener(v -> showService());
    }

    private void chooseZip(int request) {
        Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.putExtra(Intent.EXTRA_MIME_TYPES,new String[]{"application/zip","application/x-zip-compressed","application/octet-stream"});
        startActivityForResult(intent,request);
    }

    private static int activeLanguage(Activity activity) {
        String code=activity.getSharedPreferences("localization",MODE_PRIVATE).getString("code","jp");
        int index=Arrays.asList(CODES).indexOf(code);
        return index>0 && LanguagePacks.installed(activity,code) ? index : 0;
    }

    private void selectLanguage(int index) {
        getSharedPreferences("localization",MODE_PRIVATE).edit().putString("code",CODES[index]).apply();
        showService();
    }

    private void showLanguage(int index, String message) {
        pendingLanguage=index;
        LinearLayout root=base(LANGUAGES[index]);
        hint(root,"Allow 180 MB free. Download from GitHub or import the desktop ZIP.\n"
                +LanguagePacks.filename(CODES[index]));
        LinearLayout choices=line(root);
        primary(choices,"Download").setOnClickListener(v -> installLanguage(null));
        secondary(choices,"Import ZIP").setOnClickListener(v -> chooseZip(PICK_LANGUAGE));
        secondary(root,"Back").setOnClickListener(v -> showService());
        status=hint(root,message);
    }

    private void installLanguage(Uri uri) {
        if (busy || pendingLanguage==0) return;
        int index=pendingLanguage;
        busy=true;
        getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        LinearLayout root=base(LANGUAGES[index]);
        status=hint(root,uri==null ? "Downloading language…" : "Importing ZIP…");
        android.widget.ProgressBar bar=progressBar(root);
        copyExecutor.execute(() -> {
            String error=null;
            try {
                LanguagePacks.install(this,CODES[index],uri,percent -> runOnUiThread(() -> {
                    bar.setProgress(percent);
                    if (percent>=50) status.setText("Installing language…");
                }));
            } catch (Exception e) {
                error="Installation failed. "+e.getMessage();
            }
            String message=error;
            runOnUiThread(() -> {
                busy=false;
                getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                if (isDestroyed()) return;
                if (message==null) selectLanguage(index);
                else showLanguage(index,message);
            });
        });
    }

    private android.widget.ProgressBar progressBar(LinearLayout root) {
        android.widget.ProgressBar bar=new android.widget.ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);
        bar.setProgressTintList(ColorStateList.valueOf(0xffed2148));
        root.addView(bar,new LinearLayout.LayoutParams(-1,dp(36)));
        return bar;
    }

    private void showHd(String message) {
        hdPage=true;
        LinearLayout root=base("Hybrid HD   /   4×");
        if (hd.installed()) {
            hint(root, "2,396 textures   /   Changes apply on the next launch.");
            LinearLayout choices=line(root);
            action(choices,"Original",!hd.enabled()).setOnClickListener(v -> { hd.enable(false); showHd(""); });
            action(choices,"Hybrid HD",hd.enabled()).setOnClickListener(v -> { hd.enable(true); showHd(""); });
            secondary(root,"Remove HD pack").setOnClickListener(v ->
                new android.app.AlertDialog.Builder(this).setTitle("Remove Hybrid HD?")
                    .setMessage("The game and your saves will stay on this device.")
                    .setNegativeButton("Cancel",null)
                    .setPositiveButton("Remove",(d,which) -> runHd(null,true)).show());
        } else {
            hint(root, "654 MB   /   Allow 1.5 GB free during setup.\nUse the same ZIP as the desktop launcher.");
            LinearLayout choices=line(root);
            primary(choices,"Download").setOnClickListener(v -> runHd(null,false));
            secondary(choices,"Import ZIP").setOnClickListener(v -> chooseZip(PICK_HD));
        }
        secondary(root,"Done").setOnClickListener(v -> showService());
        status=hint(root,message);
    }

    private void runHd(Uri uri, boolean remove) {
        if (busy) return;
        busy=true;
        hd.cancelled=false;
        getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        LinearLayout root=base("Hybrid HD   /   4×");
        status=hint(root,remove ? "Removing textures…" : uri==null ? "Connecting to GitHub…" : "Reading ZIP…");
        android.widget.ProgressBar bar=progressBar(root);
        bar.setIndeterminate(remove);
        if (!remove) secondary(root,"Cancel").setOnClickListener(v -> {
            hd.cancelled=true;
            v.setEnabled(false);
            status.setText("Cancelling…");
        });
        copyExecutor.execute(() -> {
            String result;
            try {
                if (remove) hd.remove();
                else hd.install(uri,(percent,label) -> runOnUiThread(() -> {
                    if (!hd.cancelled) { bar.setProgress(percent); status.setText(label); }
                }));
                result=remove ? "HD pack removed." : "Hybrid HD installed and enabled.";
            } catch (Exception e) {
                result=hd.cancelled ? "Cancelled." : "HD setup failed. " + e.getMessage();
            }
            String message=result;
            runOnUiThread(() -> {
                busy=false;
                getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                if (!isDestroyed()) showHd(message);
            });
        });
    }

    private void showService() {
        hdPage=false;
        pendingLanguage=0;
        busy=false; reinstall=false; controls=false;
        buttons.clear(); labels.clear(); pending.clear();
        LinearLayout root=base("Ready to play");
        hint(root,"Game data installed   /   " + Assets.gb(Assets.freeSpace(this)) + " free");
        primary(root,"Play").setOnClickListener(v -> launchGame());
        int current=activeLanguage(this);
        secondary(root,"Game language   ·   "+LANGUAGES[current]).setOnClickListener(v ->
                new android.app.AlertDialog.Builder(this).setTitle("Game language")
                    .setSingleChoiceItems(LANGUAGES,current,(dialog,index) -> {
                        dialog.dismiss();
                        if (index==0 || LanguagePacks.installed(this,CODES[index])) selectLanguage(index);
                        else showLanguage(index,"");
                    }).setNegativeButton(android.R.string.cancel,null).show());
        LinearLayout settings=line(root);
        secondary(settings,"Touch controls").setOnClickListener(v -> showControls());
        secondary(settings,hd.enabled() ? "Hybrid HD   ·   On" : "Hybrid HD").setOnClickListener(v -> showHd(""));
        LinearLayout tools=line(root);
        secondary(tools,"Game data").setOnClickListener(v -> showPicker(true));
        secondary(tools,"Share log").setOnClickListener(v -> shareLog());
        status=hint(root,"");
    }

    private void showPicker(boolean fromService) {
        busy = false;
        reinstall = fromService;
        buttons.clear(); labels.clear(); pending.clear();
        LinearLayout root = base(fromService ? "Game data" : "Set up your game");
        hint(root, fromService
                ? "Select the game package again. The firmware and licence are already installed; your saves stay untouched."
                : "Select your original Vita PKG, firmware dump and matching work.bin.\nThe installer decrypts and prepares the game before launching it.");
        addFile(root, "pkg", "Game package  ·  PCSG00615.pkg");
        addFile(root, "firmware", "Vita firmware  ·  PSVUPDAT.PUP");
        addFile(root, "work", "License  ·  work.bin");
        primary(root, fromService ? "REINSTALL  ·  LAUNCH GAME" : "CHECK FILES  ·  LAUNCH GAME")
                .setOnClickListener(v -> installAndLaunch());
        if (fromService) secondary(root, "CANCEL").setOnClickListener(v -> showService());
        status = new TextView(this);
        status.setTextColor(Color.rgb(210, 190, 170)); status.setTextSize(14);
        status.setPadding(0, (int) (12 * getResources().getDisplayMetrics().density), 0, 0);
        root.addView(status);
        refreshButtons();
    }

    private void addFile(LinearLayout root, String key, String label) {
        Button button = secondary(root,label);
        button.setOnClickListener(v -> choose(key));
        buttons.put(key, button); labels.put(key, label);
    }

    private void choose(String key) {
        picking = Arrays.asList(KEYS).indexOf(key);
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("application/octet-stream");
        i.putExtra(Intent.EXTRA_MIME_TYPES, new String[]{"application/octet-stream", "*/*"});
        startActivityForResult(i, PICK);
    }

    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request == PICK_LANGUAGE) {
            if (result == RESULT_OK && data != null && data.getData() != null) installLanguage(data.getData());
            return;
        }
        if (request == PICK_HD) {
            if (result == RESULT_OK && data != null && data.getData() != null) runHd(data.getData(),false);
            else showHd("");
            return;
        }
        if (request != PICK) return;
        if (result != RESULT_OK || data == null || data.getData() == null || picking < 0) return;
        String key = KEYS[picking];
        Uri uri = data.getData();
        try { getContentResolver().takePersistableUriPermission(uri, Intent.FLAG_GRANT_READ_URI_PERMISSION); } catch (Exception ignored) {}
        pending.put(key, uri); refreshButtons();
    }

    private void refreshButtons() {
        for (Map.Entry<String, Button> e : buttons.entrySet()) {
            String key = e.getKey();
            boolean selected = pending.containsKey(key);
            boolean installed = key.equals("firmware") ? Assets.hasFirmware(this)
                    : key.equals("work") && Assets.hasWork(this);
            String state = selected ? "SELECTED" : installed ? "INSTALLED" : "CHOOSE FILE";
            e.getValue().setText(labels.get(key) + "  ·  " + state);
            e.getValue().setTextColor(selected || installed ? Color.rgb(90, 210, 140) : Color.rgb(225, 218, 208));
        }
    }

    private void installAndLaunch() {
        if (!allSelected()) { status.setText("Select the game package (and any missing files) first."); return; }
        status.setText("Validating files and decrypting game package…");
        busy = true;
        for (Button b : buttons.values()) b.setEnabled(false);
        copyExecutor.execute(() -> {
            try {
                Assets.install(this, pending, text -> runOnUiThread(() -> status.setText(text)));
                busy = false;
                runOnUiThread(this::launchGame);
            } catch (Exception e) {
                busy = false;
                runOnUiThread(() -> {
                    status.setText("Error: " + e.getMessage());
                    for (Button b : buttons.values()) b.setEnabled(true);
                });
            }
        });
    }

    /** Complete an install whose files were staged over ADB (development/testing). */
    private void startAutoInstall() {
        status.setText("Preparing game data from the staged package…");
        busy = true;
        copyExecutor.execute(() -> {
            try {
                Assets.decryptSource(this, text -> runOnUiThread(() -> status.setText(text)));
                busy = false;
                runOnUiThread(this::launchGame);
            } catch (Exception e) {
                busy = false;
                runOnUiThread(() -> {
                    status.setText("Error: " + e.getMessage());
                    for (Button b : buttons.values()) b.setEnabled(true);
                });
            }
        });
    }

    private boolean allSelected() {
        if (!pending.containsKey("pkg")) return false;
        if (!pending.containsKey("firmware") && !Assets.hasFirmware(this)) return false;
        if (!pending.containsKey("work") && !Assets.hasWork(this)) return false;
        return true;
    }

    private void launchGame() {
        reinstall=false;
        startActivity(new Intent(this, GameActivity.class));
        /* No finish(): Back from the game returns to this service screen. */
    }

    private void shareLog() {
        StringBuilder sb = new StringBuilder();
        sb.append("Tokyo Ghoul: JAIL — Android log\n");
        sb.append("Device: ").append(Build.MANUFACTURER).append(' ').append(Build.MODEL).append('\n');
        sb.append("Android: ").append(Build.VERSION.RELEASE)
                .append(" (SDK ").append(Build.VERSION.SDK_INT).append(")\n");
        if (Build.SUPPORTED_ABIS.length > 0) sb.append("ABI: ").append(Build.SUPPORTED_ABIS[0]).append('\n');
        try {
            sb.append("App: ").append(getPackageManager().getPackageInfo(getPackageName(), 0).versionName).append('\n');
        } catch (Exception ignored) {}
        sb.append("Free space: ").append(Assets.gb(Assets.freeSpace(this))).append('\n');
        File log = new File(getFilesDir(), "runtime.log");
        if (log.isFile()) {
            sb.append("\n--- runtime.log (tail) ---\n");
            sb.append(readTail(log, 200 * 1024));
        } else {
            sb.append("\n(no runtime.log yet)\n");
        }
        if (status != null && status.getText().length() > 0) {
            sb.append("\n--- launcher ---\n").append(status.getText()).append('\n');
        }
        Intent send = new Intent(Intent.ACTION_SEND).setType("text/plain");
        send.putExtra(Intent.EXTRA_SUBJECT, "JAIL Android log");
        send.putExtra(Intent.EXTRA_TEXT, sb.toString());
        startActivity(Intent.createChooser(send, "Share log"));
    }

    private static String readTail(File f, int max) {
        try (RandomAccessFile raf = new RandomAccessFile(f, "r")) {
            long start = Math.max(0, raf.length() - max);
            raf.seek(start);
            byte[] buf = new byte[(int) (raf.length() - start)];
            raf.readFully(buf);
            String s = new String(buf, StandardCharsets.UTF_8);
            return start > 0 ? "…(truncated)…\n" + s : s;
        } catch (Exception e) {
            return "(cannot read log: " + e.getMessage() + ")\n";
        }
    }

    static String[] gameArguments(Activity activity) {
        ArrayList<String> args = new ArrayList<>(); String base = activity.getFilesDir().getAbsolutePath();
        args.add("--base-dir"); args.add(base); args.add("--lang"); args.add("en_us");
        args.add("--log"); args.add("1");
        // Let SDL open physical Bluetooth/USB controllers. The runtime restores the touch layout on disconnect.
        args.add("--gamepad");
        SharedPreferences prefs=activity.getSharedPreferences(PREFS,MODE_PRIVATE);
        HybridHd textures=new HybridHd(activity);
        int language=activeLanguage(activity);
        args.add("--env");
        args.add("RECOMP_ANDROID_NO_INTRO=1,RECOMP_OSB="+MODES[prefs.getInt("mode",0)]
                +",JAIL_TOUCH_PERCENT="+SIZES[prefs.getInt("size",1)]
                +",JAIL_TOUCH_PANELS="+prefs.getInt("layout",0)
                +",JAIL_LOCALIZATION="+(language==0 ? "" : LanguagePacks.target(activity,CODES[language]).getAbsolutePath())
                +",RECOMP_TEXTURE_PACK="+(textures.enabled() ? textures.pack.getAbsolutePath() : ""));
        return args.toArray(new String[0]);
    }

    static final class Assets {
        private static final byte[] PUP_MAGIC = {'S', 'C', 'E', 'U', 'F'};
        private static final byte[] CONTENT_ID = "JP0700-PCSG00615_00-TOKYOGHOUL000001".getBytes();
        /* Preparing the data needs the ~1 GB PKG copy, the ~1 GB encrypted
           intermediate tree and the ~1 GB decrypted app0. */
        private static final long DECRYPT_SPACE = 2_200_000_000L;

        static boolean valid(Activity a) {
            File source = new File(a.getFilesDir(), "source");
            return validGameImage(new File(new File(a.getFilesDir(), "jail"), "game.img"))
                    && validPup(new File(source, "PSVUPDAT.PUP"))
                    && validWork(new File(source, "work.bin"))
                    && validApp0(a);
        }

        static boolean hasFirmware(Activity a) {
            return validPup(new File(new File(a.getFilesDir(), "source"), "PSVUPDAT.PUP"));
        }

        static boolean hasWork(Activity a) {
            return validWork(new File(new File(a.getFilesDir(), "source"), "work.bin"));
        }

        /* the recompiled image starts with "VRIM". A PSN .pkg or the app0 archive is
         * about 1 GB and is not a game image: accepting one made the runtime print
         * "not an image" and crash, so the check now names the file it wants. */
        private static boolean validGameImage(File f) {
            if (!validFile(f, 1024 * 1024)) return false;
            try (InputStream in = new java.io.FileInputStream(f)) {
                byte[] h = new byte[4]; if (in.read(h) < h.length) return false;
                return h[0] == 'V' && h[1] == 'R' && h[2] == 'I' && h[3] == 'M';
            } catch (Exception e) { return false; }
        }

        static void install(Activity a, Map<String, Uri> files, Status status) throws Exception {
            File jail = new File(a.getFilesDir(), "jail"); File source = new File(a.getFilesDir(), "source");
            if (!jail.mkdirs() && !jail.isDirectory()) throw new Exception("cannot create app storage");
            if (!source.mkdirs() && !source.isDirectory()) throw new Exception("cannot create app storage");
            installBundledGameImage(a);

            Uri firmware = files.get("firmware");
            Uri work = files.get("work");
            Uri pkgUri = files.get("pkg");
            if (firmware != null) copy(a, firmware, new File(source, "PSVUPDAT.PUP"), 0x80);
            else if (!hasFirmware(a)) throw new Exception("PSVUPDAT.PUP is missing");
            if (work != null) copy(a, work, new File(source, "work.bin"), 512);
            else if (!hasWork(a)) throw new Exception("work.bin is missing");
            if (pkgUri == null) throw new Exception("the game package is missing");

            long pkgSize = sizeOf(a, pkgUri);
            long needed = (pkgSize > 0 ? pkgSize : 1_100_000_000L) + DECRYPT_SPACE;
            requireSpace(a, needed, "the game package");

            File pkg = new File(source, "game.pkg");
            status.set("Copying package… (about 1 GB)");
            copy(a, pkgUri, pkg, 0x100);
            if (!validPkg(pkg)) { pkg.delete(); throw new Exception("the selected file is not a Vita PKG"); }
            decryptSource(a, status);
            if (!valid(a)) throw new Exception("one or more files are invalid");
        }

        static void decryptSource(Activity a, Status status) throws Exception {
            File source = new File(a.getFilesDir(), "source");
            File pkg = new File(source, "game.pkg");
            if (!validPkg(pkg)) throw new Exception("game.pkg is missing");
            if (!validWork(new File(source, "work.bin"))) throw new Exception("work.bin is invalid");
            requireSpace(a, DECRYPT_SPACE, "the decrypted game data");
            status.set("Decrypting game data…  (saves are kept)");
            VitaDecryptor.decryptPkg(pkg, new File(source, "work.bin"), new File(a.getFilesDir(), "fs"),
                    (stage, done, total) -> status.set(total > 1
                            ? stage + "… " + (done * 100 / total) + "%"
                            : stage + "…"));
            /* The ~1 GB copy is only needed for the random access during
               decryption; the user's original stays untouched. */
            pkg.delete();
        }

        static boolean canAutoInstall(Activity a) {
            File source = new File(a.getFilesDir(), "source");
            return validPkg(new File(source, "game.pkg"))
                    && validPup(new File(source, "PSVUPDAT.PUP"))
                    && validWork(new File(source, "work.bin"))
                    && !validApp0(a);
        }

        static long freeSpace(Activity a) {
            try {
                StatFs fs = new StatFs(a.getFilesDir().getAbsolutePath());
                return fs.getAvailableBytes();
            } catch (Exception e) {
                return 0;
            }
        }

        static String gb(long bytes) {
            return String.format(Locale.US, "%.1f GB", bytes / 1e9);
        }

        static void requireSpace(Activity a, long needed, String what) throws Exception {
            String message = VitaDecryptor.spaceMessage(freeSpace(a), needed, what);
            if (message != null) throw new Exception(message);
        }

        private static long sizeOf(Activity a, Uri uri) {
            try (Cursor c = a.getContentResolver().query(uri, new String[]{OpenableColumns.SIZE}, null, null, null)) {
                if (c != null && c.moveToFirst() && !c.isNull(0)) return c.getLong(0);
            } catch (Exception ignored) {}
            return 0;
        }

        private static boolean validPkg(File f) {
            if (!validFile(f, 0x100)) return false;
            try (InputStream in = new java.io.FileInputStream(f)) {
                byte[] h = new byte[4];
                if (in.read(h) < 4) return false;
                return (h[0] & 0xFF) == 0x7F && h[1] == 'P' && h[2] == 'K' && h[3] == 'G';
            } catch (Exception e) { return false; }
        }

        private static boolean validApp0(Activity a) {
            File root = new File(new File(a.getFilesDir(), "fs"), "app0");
            // The decrypted Vita app produced by vitadecrypt keeps the executable
            // at the content root; PSP2_GAME contains metadata and resources.
            return new File(root, "eboot.bin").isFile()
                    && new File(root, "game.json").isFile();
        }

        private static void installBundledGameImage(Activity a) throws Exception {
            File jail = new File(a.getFilesDir(), "jail");
            if (!jail.mkdirs() && !jail.isDirectory()) throw new Exception("cannot create app storage");
            File out = new File(jail, "game.img");
            long size;
            try (InputStream probe = a.getAssets().open("game.img")) { size = probe.available(); }
            if (!out.isFile() || out.length() != size) copyAsset(a, "game.img", out);
        }

        static void installBundledModules(Activity a) throws Exception {
            File jail = new File(a.getFilesDir(), "jail");
            if (!jail.mkdirs() && !jail.isDirectory()) throw new Exception("cannot create app storage");
            for (String name : BUNDLED_MODULES) {
                File out = new File(jail, name);
                long assetSize;
                try (InputStream probe = a.getAssets().open(name)) {
                    assetSize = probe.available();
                }
                if (out.isFile() && out.length() == assetSize) continue;
                copyAsset(a, name, out);
            }
        }

        private static void copyAsset(Activity a, String name, File out) throws Exception {
            File tmp = new File(out.getPath() + ".part");
            try (InputStream in = a.getAssets().open(name); FileOutputStream fos = new FileOutputStream(tmp)) {
                byte[] buf = new byte[64 * 1024]; int n;
                while ((n = in.read(buf)) != -1) fos.write(buf, 0, n);
                fos.getFD().sync();
            }
            if (!tmp.renameTo(out)) { tmp.delete(); throw new Exception("cannot install " + name); }
        }

        private static void copy(Activity a, Uri uri, File out, long minimum) throws Exception {
            File tmp = new File(out.getPath() + ".part"); long total = 0; byte[] buf = new byte[1024 * 1024];
            try (InputStream in = a.getContentResolver().openInputStream(uri); FileOutputStream fos = new FileOutputStream(tmp)) {
                if (in == null) throw new Exception("cannot open selected file"); int n;
                while ((n = in.read(buf)) != -1) { fos.write(buf, 0, n); total += n; }
                fos.getFD().sync();
            }
            if (total < minimum || !tmp.renameTo(out)) { tmp.delete(); throw new Exception("invalid file: " + out.getName()); }
        }

        private static boolean validFile(File f, long min) { return f.isFile() && f.length() >= min; }

        private static boolean validPup(File f) {
            if (!validFile(f, 0x80)) return false;
            try (InputStream in = new java.io.FileInputStream(f)) {
                byte[] h = new byte[0x80]; if (in.read(h) < h.length) return false;
                for (int i = 0; i < PUP_MAGIC.length; i++) if (h[i] != PUP_MAGIC[i]) return false;
                boolean version = h[0x10] != 0 || h[0x11] != 0 || h[0x12] != 0 || h[0x13] != 0;
                boolean entries = h[0x18] != 0 || h[0x19] != 0 || h[0x1a] != 0 || h[0x1b] != 0;
                return version && entries;
            } catch (Exception e) { return false; }
        }

        private static boolean validWork(File f) {
            if (f.length() != 512) return false;
            try { byte[] data = java.nio.file.Files.readAllBytes(f.toPath());
                outer: for (int i = 0; i + CONTENT_ID.length <= data.length; i++) {
                    for (int j = 0; j < CONTENT_ID.length; j++) if (data[i + j] != CONTENT_ID[j]) continue outer;
                    return true;
                }
            } catch (Exception ignored) {}
            return false;
        }
    }
}
