#include <SDL3/SDL.h>
#include <android/bitmap.h>
#include <jni.h>
#include <string.h>

// The SDL render thread may be attached by native code. Resolve the method
// through the running activity so we use its application class loader.
SDL_Surface *jail_android_webp(const char *path) {
    JNIEnv *env = SDL_GetAndroidJNIEnv();
    if (!env || (*env)->PushLocalFrame(env, 8) < 0) return NULL;
    SDL_Surface *surface = NULL;
    jobject activity = SDL_GetAndroidActivity();
    if (!activity) goto done;
    jclass cls = (*env)->GetObjectClass(env, activity);
    if (!cls) goto done;
    jmethodID decode = (*env)->GetStaticMethodID(env, cls, "decodeTexture",
        "(Ljava/lang/String;)Landroid/graphics/Bitmap;");
    if (!decode) goto done;
    jstring name = (*env)->NewStringUTF(env, path);
    if (!name) goto done;
    jobject bitmap = (*env)->CallStaticObjectMethod(env, cls, decode, name);
    if ((*env)->ExceptionCheck(env) || !bitmap) goto done;
    AndroidBitmapInfo info;
    void *pixels;
    if (AndroidBitmap_getInfo(env, bitmap, &info) == ANDROID_BITMAP_RESULT_SUCCESS &&
        info.format == ANDROID_BITMAP_FORMAT_RGBA_8888 &&
        AndroidBitmap_lockPixels(env, bitmap, &pixels) == ANDROID_BITMAP_RESULT_SUCCESS) {
        surface = SDL_CreateSurface(info.width, info.height, SDL_PIXELFORMAT_RGBA32);
        if (surface) {
            for (unsigned y = 0; y < info.height; ++y)
                memcpy((Uint8 *)surface->pixels + y * surface->pitch,
                       (Uint8 *)pixels + y * info.stride, info.width * 4);
        }
        AndroidBitmap_unlockPixels(env, bitmap);
    }
    jclass type = (*env)->GetObjectClass(env, bitmap);
    jmethodID recycle = type ? (*env)->GetMethodID(env, type, "recycle", "()V") : NULL;
    if (recycle) (*env)->CallVoidMethod(env, bitmap, recycle);
done:
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    (*env)->PopLocalFrame(env, NULL);
    return surface;
}
