package com.android.gazetsuv2.screen;

import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.util.AttributeSet;
import android.view.MotionEvent;
import android.view.View;
import android.view.animation.AccelerateDecelerateInterpolator;

public class AppleSwitch extends View {

    // Colors
    private int colorOn = Color.parseColor("#34C759"); // iOS Green
    private int colorOff = Color.parseColor("#E5E5EA"); // iOS Gray
    private int colorThumb = Color.WHITE;
    private int colorDisabled = Color.parseColor("#D1D1D6");

    // Paint objects
    private Paint trackPaint;
    private Paint thumbPaint;
    private Paint shadowPaint;

    // Dimensions
    private float trackWidth;
    private float trackHeight;
    private float thumbRadius;
    private float thumbOffset = 0;
    private float trackRadius;

    // State
    private boolean isChecked = false;
    private boolean isEnabled = true;
    private float animationProgress = 0f;

    // Animation
    private ValueAnimator animator;

    // Listener
    private OnCheckedChangeListener listener;

    public interface OnCheckedChangeListener {
        void onCheckedChanged(AppleSwitch switchView, boolean isChecked);
    }

    public AppleSwitch(Context context) {
        super(context);
        init();
    }

    public AppleSwitch(Context context, AttributeSet attrs) {
        super(context, attrs);
        init();
    }

    public AppleSwitch(Context context, AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
        init();
    }

    private void init() {
        // Initialize dimensions (iOS Switch: 51x31)
        trackWidth = dpToPx(51);
        trackHeight = dpToPx(31);
        thumbRadius = dpToPx(27) / 2f;
        trackRadius = trackHeight / 2f;

        // Initialize paints
        trackPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        trackPaint.setStyle(Paint.Style.FILL);

        thumbPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        thumbPaint.setColor(colorThumb);
        thumbPaint.setStyle(Paint.Style.FILL);

        shadowPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        shadowPaint.setColor(Color.argb(40, 0, 0, 0));
        shadowPaint.setStyle(Paint.Style.FILL);

        setClickable(true);
        setFocusable(true);
    }

    @Override
    protected void onMeasure(int widthMeasureSpec, int heightMeasureSpec) {
        int width = (int) (trackWidth + dpToPx(4));
        int height = (int) (trackHeight + dpToPx(4));
        setMeasuredDimension(width, height);
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);

        float centerX = getWidth() / 2f;
        float centerY = getHeight() / 2f;

        // Calculate current color based on animation progress
        int currentTrackColor;
        if (isEnabled) {
            currentTrackColor = blendColors(colorOff, colorOn, animationProgress);
        } else {
            currentTrackColor = colorDisabled;
        }

        trackPaint.setColor(currentTrackColor);

        // Draw track (rounded rectangle)
        RectF trackRect = new RectF(
                centerX - trackWidth / 2f,
                centerY - trackHeight / 2f,
                centerX + trackWidth / 2f,
                centerY + trackHeight / 2f
        );
        canvas.drawRoundRect(trackRect, trackRadius, trackRadius, trackPaint);

        // Calculate thumb position
        float thumbStartX = centerX - trackWidth / 2f + thumbRadius + dpToPx(2);
        float thumbEndX = centerX + trackWidth / 2f - thumbRadius - dpToPx(2);
        float thumbX = thumbStartX + (thumbEndX - thumbStartX) * animationProgress;

        // Draw thumb shadow
        canvas.drawCircle(thumbX, centerY + dpToPx(1), thumbRadius, shadowPaint);

        // Draw thumb
        canvas.drawCircle(thumbX, centerY, thumbRadius, thumbPaint);
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        if (!isEnabled) {
            return false;
        }

        switch (event.getAction()) {
            case MotionEvent.ACTION_DOWN:
                return true;
            case MotionEvent.ACTION_UP:
                toggle();
                performClick();
                return true;
        }
        return super.onTouchEvent(event);
    }

    @Override
    public boolean performClick() {
        return super.performClick();
    }

    public void toggle() {
        setChecked(!isChecked);
    }

    public void setChecked(boolean checked) {
        if (isChecked != checked) {
            isChecked = checked;
            animateSwitch(checked);

            if (listener != null) {
                listener.onCheckedChanged(this, checked);
            }
        }
    }

    public void setCheckedImmediately(boolean checked) {
        isChecked = checked;
        animationProgress = checked ? 1f : 0f;
        invalidate();
    }

    public boolean isChecked() {
        return isChecked;
    }

    public void setOnCheckedChangeListener(OnCheckedChangeListener listener) {
        this.listener = listener;
    }

    @Override
    public void setEnabled(boolean enabled) {
        super.setEnabled(enabled);
        this.isEnabled = enabled;
        invalidate();
    }

    public AppleSwitch setColorOn(int color) {
        this.colorOn = color;
        invalidate();
        return this;
    }

    public AppleSwitch setColorOff(int color) {
        this.colorOff = color;
        invalidate();
        return this;
    }

    public AppleSwitch setThumbColor(int color) {
        this.colorThumb = color;
        thumbPaint.setColor(color);
        invalidate();
        return this;
    }

    private void animateSwitch(boolean toChecked) {
        if (animator != null && animator.isRunning()) {
            animator.cancel();
        }

        float startProgress = animationProgress;
        float endProgress = toChecked ? 1f : 0f;

        animator = ValueAnimator.ofFloat(startProgress, endProgress);
        animator.setDuration(250);
        animator.setInterpolator(new AccelerateDecelerateInterpolator());
        animator.addUpdateListener(animation -> {
            animationProgress = (float) animation.getAnimatedValue();
            invalidate();
        });
        animator.start();
    }

    private int blendColors(int color1, int color2, float ratio) {
        float inverseRatio = 1f - ratio;

        int r = (int) (Color.red(color1) * inverseRatio + Color.red(color2) * ratio);
        int g = (int) (Color.green(color1) * inverseRatio + Color.green(color2) * ratio);
        int b = (int) (Color.blue(color1) * inverseRatio + Color.blue(color2) * ratio);
        int a = (int) (Color.alpha(color1) * inverseRatio + Color.alpha(color2) * ratio);

        return Color.argb(a, r, g, b);
    }

    private float dpToPx(float dp) {
        return dp * getContext().getResources().getDisplayMetrics().density;
    }
}