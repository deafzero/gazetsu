package com.android.gazetsuv2.screen;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.view.View;
import android.view.ViewGroup;

public class Divider extends View {

    public enum Orientation {
        HORIZONTAL,
        VERTICAL
    }

    private Paint paint;
    private Orientation orientation;
    private int thickness;
    private int color;

    public Divider(Context context) {
        this(context, Orientation.HORIZONTAL);
    }

    public Divider(Context context, Orientation orientation) {
        this(context, orientation, dpToPx(context, 1), 0xFFDDDDDD);
    }

    public Divider(Context context, Orientation orientation, int thicknessPx, int color) {
        super(context);
        this.orientation = orientation;
        this.thickness = thicknessPx;
        this.color = color;

        paint = new Paint();
        paint.setColor(color);
        paint.setStyle(Paint.Style.FILL);

        setupLayoutParams();
    }

    private void setupLayoutParams() {
        if (orientation == Orientation.HORIZONTAL) {
            setLayoutParams(new ViewGroup.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT,
                    thickness
            ));
        } else {
            setLayoutParams(new ViewGroup.LayoutParams(
                    thickness,
                    ViewGroup.LayoutParams.MATCH_PARENT
            ));
        }
    }

    public Divider setOrientation(Orientation orientation) {
        this.orientation = orientation;
        setupLayoutParams();
        invalidate();
        return this;
    }

    public Divider setThickness(int thicknessPx) {
        this.thickness = thicknessPx;
        setupLayoutParams();
        invalidate();
        return this;
    }

    public Divider setThicknessDp(int thicknessDp) {
        this.thickness = dpToPx(getContext(), thicknessDp);
        setupLayoutParams();
        invalidate();
        return this;
    }

    public Divider setDividerColor(int color) {
        this.color = color;
        paint.setColor(color);
        invalidate();
        return this;
    }

    public Divider setMargins(int leftPx, int topPx, int rightPx, int bottomPx) {
        ViewGroup.LayoutParams lp = getLayoutParams();
        if (lp instanceof ViewGroup.MarginLayoutParams) {
            ViewGroup.MarginLayoutParams mlp = (ViewGroup.MarginLayoutParams) lp;
            mlp.setMargins(leftPx, topPx, rightPx, bottomPx);
            setLayoutParams(mlp);
        }
        return this;
    }

    public Divider setMarginsDp(int leftDp, int topDp, int rightDp, int bottomDp) {
        return setMargins(
                dpToPx(getContext(), leftDp),
                dpToPx(getContext(), topDp),
                dpToPx(getContext(), rightDp),
                dpToPx(getContext(), bottomDp)
        );
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        canvas.drawRect(0, 0, getWidth(), getHeight(), paint);
    }

    // Static factory methods
    public static Divider horizontal(Context context) {
        return new Divider(context, Orientation.HORIZONTAL);
    }

    public static Divider vertical(Context context) {
        return new Divider(context, Orientation.VERTICAL);
    }

    public static Divider horizontal(Context context, int color) {
        return new Divider(context, Orientation.HORIZONTAL, dpToPx(context, 1), color);
    }

    public static Divider vertical(Context context, int color) {
        return new Divider(context, Orientation.VERTICAL, dpToPx(context, 1), color);
    }

    public static Divider horizontal(Context context, int thicknessDp, int color) {
        return new Divider(context, Orientation.HORIZONTAL, dpToPx(context, thicknessDp), color);
    }

    public static Divider vertical(Context context, int thicknessDp, int color) {
        return new Divider(context, Orientation.VERTICAL, dpToPx(context, thicknessDp), color);
    }

    private static int dpToPx(Context context, int dp) {
        float density = context.getResources().getDisplayMetrics().density;
        return Math.round(dp * density);
    }
}