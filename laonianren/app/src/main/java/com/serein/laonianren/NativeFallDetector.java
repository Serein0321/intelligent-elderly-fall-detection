package com.serein.laonianren;

import android.graphics.Bitmap;

public class NativeFallDetector {
    private static final boolean NATIVE_AVAILABLE;
    private static final String LOAD_ERROR;

    static {
        boolean loaded = false;
        String error = "";
        try {
            System.loadLibrary("nativefall");
            loaded = true;
        } catch (UnsatisfiedLinkError exception) {
            error = exception.getMessage();
        }
        NATIVE_AVAILABLE = loaded;
        LOAD_ERROR = error == null ? "" : error;
    }

    public DetectionResult detect(Bitmap bitmap) {
        if (bitmap == null) {
            return DetectionResult.none("没有可检测的图片");
        }

        if (!NATIVE_AVAILABLE) {
            return DetectionResult.error("nativefall 未加载: " + LOAD_ERROR);
        }

        return detectNative(bitmap);
    }

    private native DetectionResult detectNative(Bitmap bitmap);
}