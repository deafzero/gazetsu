package com.android.gazetsuv2.screen;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.util.AttributeSet;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;

public class Card extends FrameLayout {

    private Paint backgroundPaint;
    private Paint shadowPaint;
    private RectF cardRect;
    private RectF shadowRect;

    private int cardColor = Color.WHITE;
    private float cornerRadius = 0;
    private float elevation = 0;
    private int shadowColor = 0x40000000;

    public Card(Context context) {
        super(context);
        init();
    }

    public Card(Context context, AttributeSet attrs) {
        super(context, attrs);
        init();
    }

    public Card(Context context, AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
        init();
    }

    private void init() {
        setWillNotDraw(false);

        backgroundPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        backgroundPaint.setColor(cardColor);
        backgroundPaint.setStyle(Paint.Style.FILL);

        shadowPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        shadowPaint.setColor(shadowColor);
        shadowPaint.setStyle(Paint.Style.FILL);

        cardRect = new RectF();
        shadowRect = new RectF();

        // Default values
        cornerRadius = dpToPx(8);
        elevation = dpToPx(4);

        // Tambah padding untuk shadow
        setPadding(
                (int)elevation,
                (int)elevation,
                (int)elevation,
                (int)elevation
        );
    }

    public Card setCardColor(int color) {
        this.cardColor = color;
        backgroundPaint.setColor(color);
        invalidate();
        return this;
    }

    public Card setCornerRadius(float radiusPx) {
        this.cornerRadius = radiusPx;
        invalidate();
        return this;
    }

    public Card setCornerRadiusDp(int radiusDp) {
        this.cornerRadius = dpToPx(radiusDp);
        invalidate();
        return this;
    }

    public Card setCardElevation(float elevationPx) {
        this.elevation = elevationPx;
        setPadding(
                (int)elevation,
                (int)elevation,
                (int)elevation,
                (int)elevation
        );
        invalidate();
        return this;
    }

    public Card setCardElevationDp(int elevationDp) {
        this.elevation = dpToPx(elevationDp);
        setPadding(
                (int)elevation,
                (int)elevation,
                (int)elevation,
                (int)elevation
        );
        invalidate();
        return this;
    }

    public Card setShadowColor(int color) {
        this.shadowColor = color;
        shadowPaint.setColor(color);
        invalidate();
        return this;
    }

    public Card setCardPadding(int leftPx, int topPx, int rightPx, int bottomPx) {
        // Set padding untuk content, tambahkan dengan elevation
        setPadding(
                leftPx + (int)elevation,
                topPx + (int)elevation,
                rightPx + (int)elevation,
                bottomPx + (int)elevation
        );
        return this;
    }

    public Card setCardPaddingDp(int leftDp, int topDp, int rightDp, int bottomDp) {
        return setCardPadding(
                dpToPx(leftDp),
                dpToPx(topDp),
                dpToPx(rightDp),
                dpToPx(bottomDp)
        );
    }

    public Card setCardPadding(int paddingPx) {
        return setCardPadding(paddingPx, paddingPx, paddingPx, paddingPx);
    }

    public Card setCardPaddingDp(int paddingDp) {
        int px = dpToPx(paddingDp);
        return setCardPadding(px, px, px, px);
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
        super.onSizeChanged(w, h, oldw, oldh);
        updateRects();
    }

    private void updateRects() {
        float shadowOffset = elevation / 2;

        shadowRect.set(
                elevation / 2,
                elevation / 2 + shadowOffset,
                getWidth() - elevation / 2,
                getHeight() - elevation / 2 + shadowOffset
        );

        cardRect.set(
                elevation / 2,
                elevation / 2,
                getWidth() - elevation / 2,
                getHeight() - elevation / 2
        );
    }

    @Override
    protected void onDraw(Canvas canvas) {
        // Draw shadow
        if (elevation > 0) {
            canvas.drawRoundRect(shadowRect, cornerRadius, cornerRadius, shadowPaint);
        }

        // Draw card background
        canvas.drawRoundRect(cardRect, cornerRadius, cornerRadius, backgroundPaint);

        super.onDraw(canvas);
    }

    private int dpToPx(int dp) {
        float density = getContext().getResources().getDisplayMetrics().density;
        return Math.round(dp * density);
    }
}