package com.android.gazetsuv2.screen;

import android.content.Context;
import android.util.AttributeSet;
import android.view.View;
import android.view.ViewGroup;

public class Row extends ViewGroup {

    public enum HorizontalArrangement {
        START,
        CENTER,
        END,
        SPACE_BETWEEN,
        SPACE_AROUND,
        SPACE_EVENLY
    }

    public enum VerticalAlignment {
        TOP,
        CENTER,
        BOTTOM
    }

    private HorizontalArrangement horizontalArrangement = HorizontalArrangement.START;
    private VerticalAlignment verticalAlignment = VerticalAlignment.TOP;
    private int spacing = 0;

    public Row(Context context) {
        super(context);
    }

    public Row(Context context, AttributeSet attrs) {
        super(context, attrs);
    }

    public Row(Context context, AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
    }

    // Setter methods untuk konfigurasi
    public Row setHorizontalArrangement(HorizontalArrangement arrangement) {
        this.horizontalArrangement = arrangement;
        requestLayout();
        return this;
    }

    public Row setVerticalAlignment(VerticalAlignment alignment) {
        this.verticalAlignment = alignment;
        requestLayout();
        return this;
    }

    public Row setSpacing(int spacingPx) {
        this.spacing = spacingPx;
        requestLayout();
        return this;
    }

    @Override
    protected void onMeasure(int widthMeasureSpec, int heightMeasureSpec) {
        int widthMode = MeasureSpec.getMode(widthMeasureSpec);
        int widthSize = MeasureSpec.getSize(widthMeasureSpec);
        int heightMode = MeasureSpec.getMode(heightMeasureSpec);
        int heightSize = MeasureSpec.getSize(heightMeasureSpec);

        int totalWidth = getPaddingLeft() + getPaddingRight();
        int maxHeight = 0;
        int visibleChildCount = 0;

        // Measure children
        for (int i = 0; i < getChildCount(); i++) {
            View child = getChildAt(i);
            if (child.getVisibility() != GONE) {
                measureChild(child, widthMeasureSpec, heightMeasureSpec);
                totalWidth += child.getMeasuredWidth();
                maxHeight = Math.max(maxHeight, child.getMeasuredHeight());
                visibleChildCount++;
            }
        }

        // Add spacing
        if (visibleChildCount > 0) {
            totalWidth += spacing * (visibleChildCount - 1);
        }

        maxHeight += getPaddingTop() + getPaddingBottom();

        int finalWidth = widthMode == MeasureSpec.EXACTLY ? widthSize : totalWidth;
        int finalHeight = heightMode == MeasureSpec.EXACTLY ? heightSize : maxHeight;

        setMeasuredDimension(finalWidth, finalHeight);
    }

    @Override
    protected void onLayout(boolean changed, int left, int top, int right, int bottom) {
        int paddingLeft = getPaddingLeft();
        int paddingTop = getPaddingTop();
        int paddingBottom = getPaddingBottom();
        int width = right - left;
        int height = bottom - top;
        int contentWidth = width - paddingLeft - getPaddingRight();

        // Calculate total children width
        int totalChildrenWidth = 0;
        int visibleChildCount = 0;
        for (int i = 0; i < getChildCount(); i++) {
            View child = getChildAt(i);
            if (child.getVisibility() != GONE) {
                totalChildrenWidth += child.getMeasuredWidth();
                visibleChildCount++;
            }
        }

        int currentX = paddingLeft;
        int extraSpace = contentWidth - totalChildrenWidth - spacing * Math.max(0, visibleChildCount - 1);

        // Calculate starting X based on horizontal arrangement
        switch (horizontalArrangement) {
            case CENTER:
                currentX += extraSpace / 2;
                break;
            case END:
                currentX += extraSpace;
                break;
            case SPACE_BETWEEN:
            case SPACE_AROUND:
            case SPACE_EVENLY:
                // Will be handled per-child
                break;
        }

        // Calculate spacing for space arrangements
        int spaceBetween = spacing;
        if (visibleChildCount > 1 && extraSpace > 0) {
            switch (horizontalArrangement) {
                case SPACE_BETWEEN:
                    spaceBetween = spacing + extraSpace / (visibleChildCount - 1);
                    break;
                case SPACE_AROUND:
                    spaceBetween = spacing + extraSpace / visibleChildCount;
                    currentX += spaceBetween / 2;
                    break;
                case SPACE_EVENLY:
                    spaceBetween = spacing + extraSpace / (visibleChildCount + 1);
                    currentX += spaceBetween;
                    break;
            }
        }

        // Layout children
        for (int i = 0; i < getChildCount(); i++) {
            View child = getChildAt(i);
            if (child.getVisibility() != GONE) {
                int childWidth = child.getMeasuredWidth();
                int childHeight = child.getMeasuredHeight();

                // Calculate Y based on vertical alignment
                int childY = paddingTop;
                switch (verticalAlignment) {
                    case CENTER:
                        childY = paddingTop + (height - paddingTop - paddingBottom - childHeight) / 2;
                        break;
                    case BOTTOM:
                        childY = height - paddingBottom - childHeight;
                        break;
                }

                child.layout(currentX, childY, currentX + childWidth, childY + childHeight);
                currentX += childWidth + spaceBetween;
            }
        }
    }

    @Override
    public LayoutParams generateLayoutParams(AttributeSet attrs) {
        return new MarginLayoutParams(getContext(), attrs);
    }

    @Override
    protected LayoutParams generateDefaultLayoutParams() {
        return new MarginLayoutParams(LayoutParams.WRAP_CONTENT, LayoutParams.WRAP_CONTENT);
    }

    @Override
    protected LayoutParams generateLayoutParams(LayoutParams p) {
        return new MarginLayoutParams(p);
    }
}