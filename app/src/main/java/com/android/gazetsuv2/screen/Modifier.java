package com.android.gazetsuv2.screen;

import android.content.Context;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.view.View;
import android.view.ViewGroup;

public class Modifier {

    private View view;
    private Context context;

    private Modifier(View view) {
        this.view = view;
        this.context = view.getContext();
    }

    public static Modifier of(View view) {
        return new Modifier(view);
    }

    // Size modifiers
    public Modifier size(int widthPx, int heightPx) {
        ViewGroup.LayoutParams params = view.getLayoutParams();
        if (params == null) {
            params = new ViewGroup.LayoutParams(widthPx, heightPx);
        } else {
            params.width = widthPx;
            params.height = heightPx;
        }
        view.setLayoutParams(params);
        return this;
    }

    public Modifier sizeDp(int widthDp, int heightDp) {
        return size(dpToPx(widthDp), dpToPx(heightDp));
    }

    public Modifier width(int widthPx) {
        ViewGroup.LayoutParams params = view.getLayoutParams();
        if (params == null) {
            params = new ViewGroup.LayoutParams(widthPx, ViewGroup.LayoutParams.WRAP_CONTENT);
        } else {
            params.width = widthPx;
        }
        view.setLayoutParams(params);
        return this;
    }

    public Modifier widthDp(int widthDp) {
        return width(dpToPx(widthDp));
    }

    public Modifier height(int heightPx) {
        ViewGroup.LayoutParams params = view.getLayoutParams();
        if (params == null) {
            params = new ViewGroup.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, heightPx);
        } else {
            params.height = heightPx;
        }
        view.setLayoutParams(params);
        return this;
    }

    public Modifier heightDp(int heightDp) {
        return height(dpToPx(heightDp));
    }

    public Modifier fillMaxWidth() {
        return width(ViewGroup.LayoutParams.MATCH_PARENT);
    }

    public Modifier fillMaxHeight() {
        return height(ViewGroup.LayoutParams.MATCH_PARENT);
    }

    public Modifier fillMaxSize() {
        return size(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT);
    }

    public Modifier wrapContentWidth() {
        return width(ViewGroup.LayoutParams.WRAP_CONTENT);
    }

    public Modifier wrapContentHeight() {
        return height(ViewGroup.LayoutParams.WRAP_CONTENT);
    }

    public Modifier wrapContentSize() {
        return size(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
    }

    // Padding modifiers
    public Modifier padding(int paddingPx) {
        view.setPadding(paddingPx, paddingPx, paddingPx, paddingPx);
        return this;
    }

    public Modifier paddingDp(int paddingDp) {
        int px = dpToPx(paddingDp);
        return padding(px);
    }

    public Modifier padding(int leftPx, int topPx, int rightPx, int bottomPx) {
        view.setPadding(leftPx, topPx, rightPx, bottomPx);
        return this;
    }

    public Modifier paddingDp(int leftDp, int topDp, int rightDp, int bottomDp) {
        return padding(dpToPx(leftDp), dpToPx(topDp), dpToPx(rightDp), dpToPx(bottomDp));
    }

    public Modifier paddingHorizontal(int paddingPx) {
        int top = view.getPaddingTop();
        int bottom = view.getPaddingBottom();
        view.setPadding(paddingPx, top, paddingPx, bottom);
        return this;
    }

    public Modifier paddingHorizontalDp(int paddingDp) {
        return paddingHorizontal(dpToPx(paddingDp));
    }

    public Modifier paddingVertical(int paddingPx) {
        int left = view.getPaddingLeft();
        int right = view.getPaddingRight();
        view.setPadding(left, paddingPx, right, paddingPx);
        return this;
    }

    public Modifier paddingVerticalDp(int paddingDp) {
        return paddingVertical(dpToPx(paddingDp));
    }

    // Margin modifiers
    public Modifier margin(int marginPx) {
        return margin(marginPx, marginPx, marginPx, marginPx);
    }

    public Modifier marginDp(int marginDp) {
        int px = dpToPx(marginDp);
        return margin(px);
    }

    public Modifier margin(int leftPx, int topPx, int rightPx, int bottomPx) {
        ViewGroup.LayoutParams params = view.getLayoutParams();
        if (params instanceof ViewGroup.MarginLayoutParams) {
            ViewGroup.MarginLayoutParams mlp = (ViewGroup.MarginLayoutParams) params;
            mlp.setMargins(leftPx, topPx, rightPx, bottomPx);
            view.setLayoutParams(mlp);
        }
        return this;
    }

    public Modifier marginDp(int leftDp, int topDp, int rightDp, int bottomDp) {
        return margin(dpToPx(leftDp), dpToPx(topDp), dpToPx(rightDp), dpToPx(bottomDp));
    }

    public Modifier marginHorizontal(int marginPx) {
        ViewGroup.LayoutParams params = view.getLayoutParams();
        if (params instanceof ViewGroup.MarginLayoutParams) {
            ViewGroup.MarginLayoutParams mlp = (ViewGroup.MarginLayoutParams) params;
            mlp.leftMargin = marginPx;
            mlp.rightMargin = marginPx;
            view.setLayoutParams(mlp);
        }
        return this;
    }

    public Modifier marginHorizontalDp(int marginDp) {
        return marginHorizontal(dpToPx(marginDp));
    }

    public Modifier marginVertical(int marginPx) {
        ViewGroup.LayoutParams params = view.getLayoutParams();
        if (params instanceof ViewGroup.MarginLayoutParams) {
            ViewGroup.MarginLayoutParams mlp = (ViewGroup.MarginLayoutParams) params;
            mlp.topMargin = marginPx;
            mlp.bottomMargin = marginPx;
            view.setLayoutParams(mlp);
        }
        return this;
    }

    public Modifier marginVerticalDp(int marginDp) {
        return marginVertical(dpToPx(marginDp));
    }

    // Background modifiers
    public Modifier background(int color) {
        view.setBackgroundColor(color);
        return this;
    }

    public Modifier background(int color, int cornerRadiusDp) {
        GradientDrawable drawable = new GradientDrawable();
        drawable.setColor(color);
        drawable.setCornerRadius(dpToPx(cornerRadiusDp));
        view.setBackground(drawable);
        return this;
    }

    public Modifier border(int color, int widthDp, int cornerRadiusDp) {
        GradientDrawable drawable = new GradientDrawable();
        drawable.setStroke(dpToPx(widthDp), color);
        drawable.setCornerRadius(dpToPx(cornerRadiusDp));
        view.setBackground(drawable);
        return this;
    }

    public Modifier backgroundWithBorder(int bgColor, int borderColor, int borderWidthDp, int cornerRadiusDp) {
        GradientDrawable drawable = new GradientDrawable();
        drawable.setColor(bgColor);
        drawable.setStroke(dpToPx(borderWidthDp), borderColor);
        drawable.setCornerRadius(dpToPx(cornerRadiusDp));
        view.setBackground(drawable);
        return this;
    }

    // Elevation modifier
    public Modifier elevation(float elevationPx) {
        view.setElevation(elevationPx);
        return this;
    }

    public Modifier elevationDp(int elevationDp) {
        return elevation(dpToPx(elevationDp));
    }

    // Alpha modifier
    public Modifier alpha(float alpha) {
        view.setAlpha(alpha);
        return this;
    }

    // Visibility modifiers
    public Modifier visible() {
        view.setVisibility(View.VISIBLE);
        return this;
    }

    public Modifier invisible() {
        view.setVisibility(View.INVISIBLE);
        return this;
    }

    public Modifier gone() {
        view.setVisibility(View.GONE);
        return this;
    }

    // Click modifier
    public Modifier clickable(boolean clickable) {
        view.setClickable(clickable);
        return this;
    }

    public Modifier onClick(View.OnClickListener listener) {
        view.setOnClickListener(listener);
        return this;
    }

    // Get the modified view
    public View build() {
        return view;
    }

    private int dpToPx(int dp) {
        float density = context.getResources().getDisplayMetrics().density;
        return Math.round(dp * density);
    }
}