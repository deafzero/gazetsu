package com.android.gazetsuv2.screen;

import android.content.Context;
import android.util.AttributeSet;
import android.view.View;
import android.view.ViewGroup;

public class Column extends ViewGroup {

    public enum VerticalArrangement {
        TOP,
        CENTER,
        BOTTOM,
        SPACE_BETWEEN,
        SPACE_AROUND,
        SPACE_EVENLY
    }

    public enum HorizontalAlignment {
        START,
        CENTER,
        END
    }

    private VerticalArrangement verticalArrangement = VerticalArrangement.TOP;
    private HorizontalAlignment horizontalAlignment = HorizontalAlignment.START;
    private int spacing = 0;

    public Column(Context context) {
        super(context);
    }

    public Column(Context context, AttributeSet attrs) {
        super(context, attrs);
    }

    public Column(Context context, AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
    }

    // Setter methods untuk konfigurasi
    public Column setVerticalArrangement(VerticalArrangement arrangement) {
        this.verticalArrangement = arrangement;
        requestLayout();
        return this;
    }

    public Column setHorizontalAlignment(HorizontalAlignment alignment) {
        this.horizontalAlignment = alignment;
        requestLayout();
        return this;
    }

    public Column setSpacing(int spacingPx) {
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

        int maxWidth = 0;
        int totalHeight = getPaddingTop() + getPaddingBottom();
        int visibleChildCount = 0;

        // Measure children
        for (int i = 0; i < getChildCount(); i++) {
            View child = getChildAt(i);
            if (child.getVisibility() != GONE) {
                measureChild(child, widthMeasureSpec, heightMeasureSpec);
                maxWidth = Math.max(maxWidth, child.getMeasuredWidth());
                totalHeight += child.getMeasuredHeight();
                visibleChildCount++;
            }
        }

        // Add spacing
        if (visibleChildCount > 0) {
            totalHeight += spacing * (visibleChildCount - 1);
        }

        maxWidth += getPaddingLeft() + getPaddingRight();

        int finalWidth = widthMode == MeasureSpec.EXACTLY ? widthSize : maxWidth;
        int finalHeight = heightMode == MeasureSpec.EXACTLY ? heightSize : totalHeight;

        setMeasuredDimension(finalWidth, finalHeight);
    }

    @Override
    protected void onLayout(boolean changed, int left, int top, int right, int bottom) {
        int paddingLeft = getPaddingLeft();
        int paddingTop = getPaddingTop();
        int paddingRight = getPaddingRight();
        int width = right - left;
        int height = bottom - top;
        int contentHeight = height - paddingTop - getPaddingBottom();

        // Calculate total children height
        int totalChildrenHeight = 0;
        int visibleChildCount = 0;
        for (int i = 0; i < getChildCount(); i++) {
            View child = getChildAt(i);
            if (child.getVisibility() != GONE) {
                totalChildrenHeight += child.getMeasuredHeight();
                visibleChildCount++;
            }
        }

        int currentY = paddingTop;
        int extraSpace = contentHeight - totalChildrenHeight - spacing * Math.max(0, visibleChildCount - 1);

        // Calculate starting Y based on vertical arrangement
        switch (verticalArrangement) {
            case CENTER:
                currentY += extraSpace / 2;
                break;
            case BOTTOM:
                currentY += extraSpace;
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
            switch (verticalArrangement) {
                case SPACE_BETWEEN:
                    spaceBetween = spacing + extraSpace / (visibleChildCount - 1);
                    break;
                case SPACE_AROUND:
                    spaceBetween = spacing + extraSpace / visibleChildCount;
                    currentY += spaceBetween / 2;
                    break;
                case SPACE_EVENLY:
                    spaceBetween = spacing + extraSpace / (visibleChildCount + 1);
                    currentY += spaceBetween;
                    break;
            }
        }

        // Layout children
        for (int i = 0; i < getChildCount(); i++) {
            View child = getChildAt(i);
            if (child.getVisibility() != GONE) {
                int childWidth = child.getMeasuredWidth();
                int childHeight = child.getMeasuredHeight();

                // Calculate X based on horizontal alignment
                int childX = paddingLeft;
                switch (horizontalAlignment) {
                    case CENTER:
                        childX = paddingLeft + (width - paddingLeft - paddingRight - childWidth) / 2;
                        break;
                    case END:
                        childX = width - paddingRight - childWidth;
                        break;
                }

                child.layout(childX, currentY, childX + childWidth, currentY + childHeight);
                currentY += childHeight + spaceBetween;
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