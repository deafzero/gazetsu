package com.android.gazetsuv2.screen;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.util.AttributeSet;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.ViewGroup;
import android.widget.TextView;
import android.annotation.SuppressLint;

@SuppressLint("AppCompatCustomView")
public class IconButton extends TextView {

    public enum ButtonStyle {
        FILLED,        // Background solid dengan icon
        OUTLINED,      // Border dengan background transparan
        TEXT,          // Text style tanpa background
        ELEVATED,      // Dengan shadow/elevation
        TONAL          // Background soft color
    }

    public enum ButtonSize {
        SMALL,         // 36dp
        MEDIUM,        // 48dp
        LARGE          // 56dp
    }

    private ButtonStyle style = ButtonStyle.FILLED;
    private ButtonSize size = ButtonSize.MEDIUM;

    private int backgroundColor = Color.parseColor("#007AFF");
    private int iconColor = Color.WHITE;
    private int rippleColor = Color.parseColor("#40FFFFFF");
    private int borderColor = Color.parseColor("#007AFF");
    private int borderWidth = dpToPx(2);
    private int cornerRadius = dpToPx(12);

    private Paint backgroundPaint;
    private Paint borderPaint;
    private Paint ripplePaint;
    private RectF rect;

    private boolean isPressed = false;
    private float pressedScale = 0.95f;

    private OnClickListener clickListener;

    public IconButton(Context context) {
        super(context);
        init();
    }

    public IconButton(Context context, AttributeSet attrs) {
        super(context, attrs);
        init();
    }

    public IconButton(Context context, AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
        init();
    }

    private void init() {
        setWillNotDraw(false);
        setClickable(true);
        setFocusable(true);
        setGravity(Gravity.CENTER);

        backgroundPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        backgroundPaint.setStyle(Paint.Style.FILL);

        borderPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        borderPaint.setStyle(Paint.Style.STROKE);

        ripplePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        ripplePaint.setStyle(Paint.Style.FILL);

        rect = new RectF();

        applySize(size);
        applyStyle(style);
    }

    // ========== STYLE CONFIGURATION ==========

    public IconButton setButtonStyle(ButtonStyle style) {
        this.style = style;
        applyStyle(style);
        invalidate();
        return this;
    }

    private void applyStyle(ButtonStyle style) {
        switch (style) {
            case FILLED:
                backgroundPaint.setColor(backgroundColor);
                setTextColor(iconColor);
                borderPaint.setStrokeWidth(0);
                break;

            case OUTLINED:
                backgroundPaint.setColor(Color.TRANSPARENT);
                setTextColor(borderColor);
                borderPaint.setColor(borderColor);
                borderPaint.setStrokeWidth(borderWidth);
                break;

            case TEXT:
                backgroundPaint.setColor(Color.TRANSPARENT);
                setTextColor(backgroundColor);
                borderPaint.setStrokeWidth(0);
                break;

            case ELEVATED:
                backgroundPaint.setColor(backgroundColor);
                setTextColor(iconColor);
                setElevation(dpToPx(4));
                borderPaint.setStrokeWidth(0);
                break;

            case TONAL:
                int tonalBg = adjustAlpha(backgroundColor, 0.12f);
                backgroundPaint.setColor(tonalBg);
                setTextColor(backgroundColor);
                borderPaint.setStrokeWidth(0);
                break;
        }
    }

    public IconButton setButtonSize(ButtonSize size) {
        this.size = size;
        applySize(size);
        requestLayout();
        return this;
    }

    private void applySize(ButtonSize size) {
        int sizeDp;
        int iconSize;

        switch (size) {
            case SMALL:
                sizeDp = 36;
                iconSize = 18;
                break;
            case LARGE:
                sizeDp = 56;
                iconSize = 28;
                break;
            case MEDIUM:
            default:
                sizeDp = 48;
                iconSize = 24;
                break;
        }

        int sizePx = dpToPx(sizeDp);
        setLayoutParams(new ViewGroup.LayoutParams(sizePx, sizePx));
        setTextSize(iconSize);
    }

    // ========== COLOR CONFIGURATION ==========

    public IconButton setButtonBackgroundColor(int color) {
        this.backgroundColor = color;
        applyStyle(style);
        invalidate();
        return this;
    }

    public IconButton setIconColor(int color) {
        this.iconColor = color;
        setTextColor(color);
        invalidate();
        return this;
    }

    public IconButton setBorderColor(int color) {
        this.borderColor = color;
        borderPaint.setColor(color);
        invalidate();
        return this;
    }

    public IconButton setRippleColor(int color) {
        this.rippleColor = color;
        return this;
    }

    // ========== SHAPE CONFIGURATION ==========

    public IconButton setCornerRadius(int radiusDp) {
        this.cornerRadius = dpToPx(radiusDp);
        invalidate();
        return this;
    }

    public IconButton setCircular() {
        // Will be calculated in onSizeChanged
        this.cornerRadius = -1; // Flag for circular
        invalidate();
        return this;
    }

    public IconButton setBorderWidth(int widthDp) {
        this.borderWidth = dpToPx(widthDp);
        borderPaint.setStrokeWidth(borderWidth);
        invalidate();
        return this;
    }

    // ========== ICON CONFIGURATION ==========

    public IconButton setIcon(String icon) {
        setText(icon);
        return this;
    }

    public IconButton setIcon(int iconResId) {
        setText(iconResId);
        return this;
    }

    // ========== DRAWING ==========

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
        super.onSizeChanged(w, h, oldw, oldh);
        updateRect();
    }

    private void updateRect() {
        float inset = borderWidth / 2f;
        rect.set(inset, inset, getWidth() - inset, getHeight() - inset);
    }

    @Override
    protected void onDraw(Canvas canvas) {
        // Calculate corner radius (circular if -1)
        float radius = cornerRadius;
        if (cornerRadius == -1) {
            radius = Math.min(getWidth(), getHeight()) / 2f;
        }

        // Apply pressed scale
        if (isPressed) {
            canvas.save();
            canvas.scale(pressedScale, pressedScale, getWidth() / 2f, getHeight() / 2f);
        }

        // Draw background
        if (style != ButtonStyle.TEXT) {
            canvas.drawRoundRect(rect, radius, radius, backgroundPaint);
        }

        // Draw border
        if (style == ButtonStyle.OUTLINED && borderWidth > 0) {
            canvas.drawRoundRect(rect, radius, radius, borderPaint);
        }

        // Draw ripple effect when pressed
        if (isPressed) {
            ripplePaint.setColor(rippleColor);
            canvas.drawRoundRect(rect, radius, radius, ripplePaint);
        }

        if (isPressed) {
            canvas.restore();
        }

        super.onDraw(canvas);
    }

    // ========== TOUCH HANDLING ==========

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        switch (event.getAction()) {
            case MotionEvent.ACTION_DOWN:
                isPressed = true;
                invalidate();
                return true;

            case MotionEvent.ACTION_UP:
                isPressed = false;
                invalidate();
                if (clickListener != null) {
                    clickListener.onClick(this);
                }
                performClick();
                return true;

            case MotionEvent.ACTION_CANCEL:
                isPressed = false;
                invalidate();
                return true;
        }
        return super.onTouchEvent(event);
    }

    @Override
    public boolean performClick() {
        return super.performClick();
    }

    @Override
    public void setOnClickListener(OnClickListener listener) {
        this.clickListener = listener;
        super.setOnClickListener(listener);
    }

    // ========== ANIMATION ==========

    public IconButton setPressedScale(float scale) {
        this.pressedScale = scale;
        return this;
    }

    public IconButton disablePressEffect() {
        this.pressedScale = 1f;
        return this;
    }

    // ========== STATIC FACTORY METHODS ==========

    public static IconButton filled(Context context, String icon, int bgColor) {
        IconButton btn = new IconButton(context);
        btn.setIcon(icon)
                .setButtonStyle(ButtonStyle.FILLED)
                .setButtonBackgroundColor(bgColor);
        return btn;
    }

    public static IconButton outlined(Context context, String icon, int color) {
        IconButton btn = new IconButton(context);
        btn.setIcon(icon)
                .setButtonStyle(ButtonStyle.OUTLINED)
                .setBorderColor(color);
        return btn;
    }

    public static IconButton text(Context context, String icon, int color) {
        IconButton btn = new IconButton(context);
        btn.setIcon(icon)
                .setButtonStyle(ButtonStyle.TEXT)
                .setIconColor(color);
        return btn;
    }

    public static IconButton elevated(Context context, String icon, int bgColor) {
        IconButton btn = new IconButton(context);
        btn.setIcon(icon)
                .setButtonStyle(ButtonStyle.ELEVATED)
                .setButtonBackgroundColor(bgColor);
        return btn;
    }

    public static IconButton tonal(Context context, String icon, int color) {
        IconButton btn = new IconButton(context);
        btn.setIcon(icon)
                .setButtonStyle(ButtonStyle.TONAL)
                .setButtonBackgroundColor(color);
        return btn;
    }

    public static IconButton circular(Context context, String icon, int bgColor) {
        IconButton btn = new IconButton(context);
        btn.setIcon(icon)
                .setButtonStyle(ButtonStyle.FILLED)
                .setButtonBackgroundColor(bgColor)
                .setCircular();
        return btn;
    }

    // ========== PRESET BUTTONS ==========

    // iOS style system buttons
    public static IconButton systemBlue(Context context, String icon) {
        return filled(context, icon, Color.parseColor("#007AFF"));
    }

    public static IconButton systemGreen(Context context, String icon) {
        return filled(context, icon, Color.parseColor("#34C759"));
    }

    public static IconButton systemRed(Context context, String icon) {
        return filled(context, icon, Color.parseColor("#FF3B30"));
    }

    public static IconButton systemOrange(Context context, String icon) {
        return filled(context, icon, Color.parseColor("#FF9500"));
    }

    public static IconButton systemPurple(Context context, String icon) {
        return filled(context, icon, Color.parseColor("#AF52DE"));
    }

    public static IconButton systemGray(Context context, String icon) {
        return filled(context, icon, Color.parseColor("#8E8E93"));
    }

    // Material style
    public static IconButton materialPrimary(Context context, String icon) {
        return filled(context, icon, Color.parseColor("#6200EE"));
    }

    public static IconButton materialSecondary(Context context, String icon) {
        return filled(context, icon, Color.parseColor("#03DAC6"));
    }

    public static IconButton materialError(Context context, String icon) {
        return filled(context, icon, Color.parseColor("#B00020"));
    }

    // ========== UTILITY ==========

    private int adjustAlpha(int color, float factor) {
        int alpha = Math.round(Color.alpha(color) * factor);
        int red = Color.red(color);
        int green = Color.green(color);
        int blue = Color.blue(color);
        return Color.argb(alpha, red, green, blue);
    }

    private int dpToPx(int dp) {
        float density = getContext().getResources().getDisplayMetrics().density;
        return Math.round(dp * density);
    }
}