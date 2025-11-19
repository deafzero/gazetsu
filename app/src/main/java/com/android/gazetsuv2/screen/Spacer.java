package com.android.gazetsuv2.screen;

import android.content.Context;
import android.view.View;
import android.view.ViewGroup;

public class Spacer extends View {

    public Spacer(Context context) {
        super(context);
        setVisibility(INVISIBLE);
    }

    public Spacer(Context context, int width, int height) {
        super(context);
        setVisibility(INVISIBLE);
        setLayoutParams(new ViewGroup.LayoutParams(width, height));
    }

    // Helper methods untuk membuat spacer dengan size spesifik
    public static Spacer width(Context context, int widthPx) {
        return new Spacer(context, widthPx, 0);
    }

    public static Spacer height(Context context, int heightPx) {
        return new Spacer(context, 0, heightPx);
    }

    public static Spacer size(Context context, int sizePx) {
        return new Spacer(context, sizePx, sizePx);
    }

    public static Spacer size(Context context, int widthPx, int heightPx) {
        return new Spacer(context, widthPx, heightPx);
    }

    // Helper untuk dp ke px conversion
    public static Spacer widthDp(Context context, int widthDp) {
        int px = dpToPx(context, widthDp);
        return new Spacer(context, px, 0);
    }

    public static Spacer heightDp(Context context, int heightDp) {
        int px = dpToPx(context, heightDp);
        return new Spacer(context, 0, px);
    }

    public static Spacer sizeDp(Context context, int sizeDp) {
        int px = dpToPx(context, sizeDp);
        return new Spacer(context, px, px);
    }

    public static Spacer sizeDp(Context context, int widthDp, int heightDp) {
        int widthPx = dpToPx(context, widthDp);
        int heightPx = dpToPx(context, heightDp);
        return new Spacer(context, widthPx, heightPx);
    }

    // Weight spacer untuk flexible spacing
    public static Spacer weight(Context context, float weight) {
        Spacer spacer = new Spacer(context);
        ViewGroup.LayoutParams params = new ViewGroup.LayoutParams(0, 0);
        spacer.setLayoutParams(params);
        spacer.setTag("weight:" + weight);
        return spacer;
    }

    private static int dpToPx(Context context, int dp) {
        float density = context.getResources().getDisplayMetrics().density;
        return Math.round(dp * density);
    }
}