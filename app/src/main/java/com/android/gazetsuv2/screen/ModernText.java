package com.android.gazetsuv2.screen;
import android.content.Context;
import android.graphics.Color;
import android.graphics.Typeface;
import android.util.AttributeSet;
import android.util.TypedValue;
import android.view.Gravity;
import android.widget.TextView;
import android.annotation.SuppressLint;

@SuppressLint("AppCompatCustomView")
public class ModernText extends TextView {

    public enum TextStyle {
        LARGE_TITLE,    // 34sp, Bold
        TITLE_1,        // 28sp, Bold
        TITLE_2,        // 22sp, Bold
        TITLE_3,        // 20sp, SemiBold
        HEADLINE,       // 17sp, SemiBold
        BODY,           // 17sp, Regular
        CALLOUT,        // 16sp, Regular
        SUBHEADLINE,    // 15sp, Regular
        FOOTNOTE,       // 13sp, Regular
        CAPTION_1,      // 12sp, Regular
        CAPTION_2       // 11sp, Regular
    }

    public enum TextWeight {
        LIGHT,
        REGULAR,
        MEDIUM,
        SEMIBOLD,
        BOLD,
        HEAVY
    }

    public enum TextColor {
        PRIMARY,
        SECONDARY,
        TERTIARY,
        QUATERNARY,
        LINK,
        SUCCESS,
        WARNING,
        ERROR
    }

    private TextStyle currentStyle = TextStyle.BODY;
    private TextWeight currentWeight = TextWeight.REGULAR;

    public ModernText(Context context) {
        super(context);
        init();
    }

    public ModernText(Context context, AttributeSet attrs) {
        super(context, attrs);
        init();
    }

    public ModernText(Context context, AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
        init();
    }

    private void init() {
        setIncludeFontPadding(false);
        applyStyle(TextStyle.BODY);
    }

    // Apply text style
    public ModernText style(TextStyle style) {
        this.currentStyle = style;
        applyStyle(style);
        return this;
    }

    private void applyStyle(TextStyle style) {
        switch (style) {
            case LARGE_TITLE:
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 34);
                applyWeight(TextWeight.BOLD);
                break;
            case TITLE_1:
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 28);
                applyWeight(TextWeight.BOLD);
                break;
            case TITLE_2:
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 22);
                applyWeight(TextWeight.BOLD);
                break;
            case TITLE_3:
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 20);
                applyWeight(TextWeight.SEMIBOLD);
                break;
            case HEADLINE:
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 17);
                applyWeight(TextWeight.SEMIBOLD);
                break;
            case BODY:
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 17);
                applyWeight(TextWeight.REGULAR);
                break;
            case CALLOUT:
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 16);
                applyWeight(TextWeight.REGULAR);
                break;
            case SUBHEADLINE:
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
                applyWeight(TextWeight.REGULAR);
                break;
            case FOOTNOTE:
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
                applyWeight(TextWeight.REGULAR);
                break;
            case CAPTION_1:
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
                applyWeight(TextWeight.REGULAR);
                break;
            case CAPTION_2:
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
                applyWeight(TextWeight.REGULAR);
                break;
        }
    }

    // Apply text weight
    public ModernText weight(TextWeight weight) {
        this.currentWeight = weight;
        applyWeight(weight);
        return this;
    }

    private void applyWeight(TextWeight weight) {
        switch (weight) {
            case LIGHT:
                setTypeface(Typeface.create("sans-serif-light", Typeface.NORMAL));
                break;
            case REGULAR:
                setTypeface(Typeface.create("sans-serif", Typeface.NORMAL));
                break;
            case MEDIUM:
                setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
                break;
            case SEMIBOLD:
                setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
                break;
            case BOLD:
                setTypeface(Typeface.create("sans-serif", Typeface.BOLD));
                break;
            case HEAVY:
                setTypeface(Typeface.create("sans-serif-black", Typeface.BOLD));
                break;
        }
    }

    // Apply semantic colors
    public ModernText color(TextColor color) {
        switch (color) {
            case PRIMARY:
                setTextColor(Color.parseColor("#000000"));
                break;
            case SECONDARY:
                setTextColor(Color.parseColor("#666666"));
                break;
            case TERTIARY:
                setTextColor(Color.parseColor("#999999"));
                break;
            case QUATERNARY:
                setTextColor(Color.parseColor("#CCCCCC"));
                break;
            case LINK:
                setTextColor(Color.parseColor("#007AFF"));
                break;
            case SUCCESS:
                setTextColor(Color.parseColor("#34C759"));
                break;
            case WARNING:
                setTextColor(Color.parseColor("#FF9500"));
                break;
            case ERROR:
                setTextColor(Color.parseColor("#FF3B30"));
                break;
        }
        return this;
    }

    // Custom color
    public ModernText color(int color) {
        setTextColor(color);
        return this;
    }

    // Alignment helpers
    public ModernText alignStart() {
        setGravity(Gravity.START | Gravity.CENTER_VERTICAL);
        return this;
    }

    public ModernText alignCenter() {
        setGravity(Gravity.CENTER);
        return this;
    }

    public ModernText alignEnd() {
        setGravity(Gravity.END | Gravity.CENTER_VERTICAL);
        return this;
    }

    // Line spacing
    public ModernText lineSpacing(float multiplier) {
        setLineSpacing(0, multiplier);
        return this;
    }

    // Letter spacing
    public ModernText letterSpacing(float spacing) {
        setLetterSpacing(spacing);
        return this;
    }

    // Max lines
    public ModernText lines(int maxLines) {
        setMaxLines(maxLines);
        return this;
    }

    // Text setting
    public ModernText text(String text) {
        setText(text);
        return this;
    }

    public ModernText text(int resId) {
        setText(resId);
        return this;
    }

    // Static factory methods
    public static ModernText largeTitle(Context context, String text) {
        ModernText tv = new ModernText(context);
        return tv.style(TextStyle.LARGE_TITLE).text(text);
    }

    public static ModernText title1(Context context, String text) {
        ModernText tv = new ModernText(context);
        return tv.style(TextStyle.TITLE_1).text(text);
    }

    public static ModernText title2(Context context, String text) {
        ModernText tv = new ModernText(context);
        return tv.style(TextStyle.TITLE_2).text(text);
    }

    public static ModernText title3(Context context, String text) {
        ModernText tv = new ModernText(context);
        return tv.style(TextStyle.TITLE_3).text(text);
    }

    public static ModernText headline(Context context, String text) {
        ModernText tv = new ModernText(context);
        return tv.style(TextStyle.HEADLINE).text(text);
    }

    public static ModernText body(Context context, String text) {
        ModernText tv = new ModernText(context);
        return tv.style(TextStyle.BODY).text(text);
    }

    public static ModernText callout(Context context, String text) {
        ModernText tv = new ModernText(context);
        return tv.style(TextStyle.CALLOUT).text(text);
    }

    public static ModernText subheadline(Context context, String text) {
        ModernText tv = new ModernText(context);
        return tv.style(TextStyle.SUBHEADLINE).text(text);
    }

    public static ModernText footnote(Context context, String text) {
        ModernText tv = new ModernText(context);
        return tv.style(TextStyle.FOOTNOTE).text(text);
    }

    public static ModernText caption1(Context context, String text) {
        ModernText tv = new ModernText(context);
        return tv.style(TextStyle.CAPTION_1).text(text);
    }

    public static ModernText caption2(Context context, String text) {
        ModernText tv = new ModernText(context);
        return tv.style(TextStyle.CAPTION_2).text(text);
    }
}