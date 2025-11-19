package com.android.gazetsuv2.helper;

import android.content.Context;
import android.util.DisplayMetrics;
import android.util.TypedValue;

public class DP {
    public static float convert(Context context, float px) {
        DisplayMetrics displayMetrics = context.getResources().getDisplayMetrics();
        return px / displayMetrics.density;
    }
}
