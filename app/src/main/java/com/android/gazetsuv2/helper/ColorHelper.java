package com.android.gazetsuv2.helper;

public class ColorHelper {

    /**
     * Mengubah alpha menggunakan float 0f..1f.
     */
    public static int withAlpha(int color, float alpha) {
        int a = (int)(Math.max(0f, Math.min(1f, alpha)) * 255);
        int r = (color >> 16) & 0xFF;
        int g = (color >> 8) & 0xFF;
        int b = color & 0xFF;
        return android.graphics.Color.argb(a, r, g, b);
    }
}
