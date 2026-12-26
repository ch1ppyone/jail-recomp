package dev.ch1ppy.jail;

import android.content.Context;
import android.net.Uri;
import java.io.File;
import java.io.IOException;
import java.nio.file.Files;

/** Exercise the real installer with a host filesystem in place of Android's document picker. */
public final class LanguagePackCheck {
    public static void main(String[] args) throws Exception {
        Context context = new Context(new File(args[0]));
        String code = args[1];
        File input = new File(args[2]);
        File target = LanguagePacks.target(context, code);
        assert !LanguagePacks.installed(context, "ja");
        if (args.length > 3) {
            try {
                LanguagePacks.install(context, code, Uri.fromFile(input));
                throw new AssertionError("Unexpected install success");
            } catch (IOException expected) {
                if (!expected.getMessage().contains(args[3])) throw expected;
            }
        } else {
            assert input.getName().equals(LanguagePacks.filename(code));
            assert !LanguagePacks.installed(context, code);
            int[] percent = {-1};
            LanguagePacks.install(context, code, Uri.fromFile(input), p -> {
                assert percent[0] <= p && p <= 100;
                percent[0] = p;
            });
            assert percent[0] == 100 && LanguagePacks.installed(context, code);
        }
        try (java.util.stream.Stream<java.nio.file.Path> children = Files.list(target.getParentFile().toPath())) {
            assert children.noneMatch(p -> p.getFileName().toString().startsWith(".install-"));
        }
        System.out.println(target.getAbsolutePath());
    }
}
