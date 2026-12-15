package dev.ch1ppy.jail;

import android.os.Bundle;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;

import org.libsdl.app.SDLActivity;

/** SDL host for the game. MainActivity owns first-run asset setup. */
public class GameActivity extends SDLActivity {
    @Override
    public void setOrientationBis(int w, int h, boolean resizable, String hint) {
        // The manifest fixes the game to landscape.
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }

    // Called from hd_webp.c. The renderer expects straight alpha.
    public static Bitmap decodeTexture(String path) {
        BitmapFactory.Options options = new BitmapFactory.Options();
        options.inPremultiplied = false;
        options.inScaled = false;
        options.inPreferredConfig = Bitmap.Config.ARGB_8888;
        return BitmapFactory.decodeFile(path, options);
    }

    @Override
    protected String[] getArguments() {
        return MainActivity.gameArguments(this);
    }
}
