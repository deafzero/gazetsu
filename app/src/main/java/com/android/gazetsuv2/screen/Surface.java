package com.android.gazetsuv2.screen;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.util.AttributeSet;
import android.widget.FrameLayout;

public class Surface extends FrameLayout {

    private Paint backgroundPaint;
    private Paint borderPaint;
    private RectF rect;

    private int surfaceColor = Color.WHITE;
    private int borderColor = Color.TRANSPARENT;
    private float borderWidth = 0;
    private float cornerRadius = 0;

    public Surface(Context context) {
        super(context);
        init();
    }

    public Surface(Context context, AttributeSet attrs) {
        super(context, attrs);
        init();
    }

    public Surface(Context context, AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
        init();
    }

    private void init() {
        setWillNotDraw(false);

        backgroundPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        backgroundPaint.setColor(surfaceColor);
        backgroundPaint.setStyle(Paint.Style.FILL);

        borderPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        borderPaint.setColor(borderColor);
        borderPaint.setStyle(Paint.Style.STROKE);
        borderPaint.setStrokeWidth(borderWidth);

        rect = new RectF();
    }

    public Surface setSurfaceColor(int color) {
        this.surfaceColor = color;
        backgroundPaint.setColor(color);
        invalidate();
        return this;
    }

    public Surface setBorder(int color, float widthPx) {
        this.borderColor = color;
        this.borderWidth = widthPx;
        borderPaint.setColor(color);
        borderPaint.setStrokeWidth(widthPx);
        invalidate();
        return this;
    }

    public Surface setBorderDp(int color, int widthDp) {
        return setBorder(color, dpToPx(widthDp));
    }

    public Surface setCornerRadius(float radiusPx) {
        this.cornerRadius = radiusPx;
        invalidate();
        return this;
    }

    public Surface setCornerRadiusDp(int radiusDp) {
        this.cornerRadius = dpToPx(radiusDp);
        invalidate();
        return this;
    }

    public Surface setSurfacePadding(int leftPx, int topPx, int rightPx, int bottomPx) {
        setPadding(leftPx, topPx, rightPx, bottomPx);
        return this;
    }

    public Surface setSurfacePaddingDp(int leftDp, int topDp, int rightDp, int bottomDp) {
        return setSurfacePadding(
                dpToPx(leftDp),
                dpToPx(topDp),
                dpToPx(rightDp),
                dpToPx(bottomDp)
        );
    }

    public Surface setSurfacePadding(int paddingPx) {
        return setSurfacePadding(paddingPx, paddingPx, paddingPx, paddingPx);
    }

    public Surface setSurfacePaddingDp(int paddingDp) {
        int px = dpToPx(paddingDp);
        return setSurfacePadding(px, px, px, px);
    }

    // Gradient support
    public Surface setGradient(int startColor, int endColor, GradientDirection direction) {
        // Implementation for gradient would go here
        // For simplicity, this is a placeholder
        return this;
    }

    public enum GradientDirection {
        TOP_TO_BOTTOM,
        LEFT_TO_RIGHT,
        TOP_LEFT_TO_BOTTOM_RIGHT,
        TOP_RIGHT_TO_BOTTOM_LEFT
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
        super.onSizeChanged(w, h, oldw, oldh);
        updateRect();
    }

    private void updateRect() {
        float halfBorder = borderWidth / 2;
        rect.set(
                halfBorder,
                halfBorder,
                getWidth() - halfBorder,
                getHeight() - halfBorder
        );
    }

    @Override
    protected void onDraw(Canvas canvas) {
        // Draw background
        canvas.drawRoundRect(rect, cornerRadius, cornerRadius, backgroundPaint);

        // Draw border if exists
        if (borderWidth > 0 && borderColor != Color.TRANSPARENT) {
            canvas.drawRoundRect(rect, cornerRadius, cornerRadius, borderPaint);
        }

        super.onDraw(canvas);
    }

    // Static factory methods
    public static Surface withColor(Context context, int color) {
        Surface surface = new Surface(context);
        surface.setSurfaceColor(color);
        return surface;
    }

    public static Surface withBorder(Context context, int backgroundColor, int borderColor, int borderWidthDp) {
        Surface surface = new Surface(context);
        surface.setSurfaceColor(backgroundColor);
        surface.setBorderDp(borderColor, borderWidthDp);
        return surface;
    }

    public static Surface rounded(Context context, int color, int cornerRadiusDp) {
        Surface surface = new Surface(context);
        surface.setSurfaceColor(color);
        surface.setCornerRadiusDp(cornerRadiusDp);
        return surface;
    }

    private int dpToPx(int dp) {
        float density = getContext().getResources().getDisplayMetrics().density;
        return Math.round(dp * density);
    }
}