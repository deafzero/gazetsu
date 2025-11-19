package com.android.gazetsuv2.screen;

import android.content.Context;
import android.util.AttributeSet;
import android.view.View;
import android.view.ViewGroup;

public class Box extends ViewGroup {

    public enum Alignment {
        TOP_START,
        TOP_CENTER,
        TOP_END,
        CENTER_START,
        CENTER,
        CENTER_END,
        BOTTOM_START,
        BOTTOM_CENTER,
        BOTTOM_END
    }

    private Alignment contentAlignment = Alignment.TOP_START;

    public Box(Context context) {
        super(context);
    }

    public Box(Context context, AttributeSet attrs) {
        super(context, attrs);
    }

    public Box(Context context, AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
    }

    public Box setContentAlignment(Alignment alignment) {
        this.contentAlignment = alignment;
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
        int maxHeight = 0;

        // Measure all children and find max dimensions
        for (int i = 0; i < getChildCount(); i++) {
            View child = getChildAt(i);
            if (child.getVisibility() != GONE) {
                measureChild(child, widthMeasureSpec, heightMeasureSpec);

                LayoutParams lp = child.getLayoutParams();
                int childWidth = child.getMeasuredWidth();
                int childHeight = child.getMeasuredHeight();

                if (lp instanceof MarginLayoutParams) {
                    MarginLayoutParams mlp = (MarginLayoutParams) lp;
                    childWidth += mlp.leftMargin + mlp.rightMargin;
                    childHeight += mlp.topMargin + mlp.bottomMargin;
                }

                maxWidth = Math.max(maxWidth, childWidth);
                maxHeight = Math.max(maxHeight, childHeight);
            }
        }

        maxWidth += getPaddingLeft() + getPaddingRight();
        maxHeight += getPaddingTop() + getPaddingBottom();

        int finalWidth = widthMode == MeasureSpec.EXACTLY ? widthSize : maxWidth;
        int finalHeight = heightMode == MeasureSpec.EXACTLY ? heightSize : maxHeight;

        setMeasuredDimension(finalWidth, finalHeight);
    }

    @Override
    protected void onLayout(boolean changed, int left, int top, int right, int bottom) {
        int paddingLeft = getPaddingLeft();
        int paddingTop = getPaddingTop();
        int paddingRight = getPaddingRight();
        int paddingBottom = getPaddingBottom();

        int width = right - left;
        int height = bottom - top;
        int contentWidth = width - paddingLeft - paddingRight;
        int contentHeight = height - paddingTop - paddingBottom;

        for (int i = 0; i < getChildCount(); i++) {
            View child = getChildAt(i);
            if (child.getVisibility() != GONE) {
                int childWidth = child.getMeasuredWidth();
                int childHeight = child.getMeasuredHeight();

                int childLeft = paddingLeft;
                int childTop = paddingTop;

                // Handle margins
                int marginLeft = 0, marginTop = 0, marginRight = 0, marginBottom = 0;
                LayoutParams lp = child.getLayoutParams();
                if (lp instanceof MarginLayoutParams) {
                    MarginLayoutParams mlp = (MarginLayoutParams) lp;
                    marginLeft = mlp.leftMargin;
                    marginTop = mlp.topMargin;
                    marginRight = mlp.rightMargin;
                    marginBottom = mlp.bottomMargin;
                }

                // Calculate position based on alignment
                switch (contentAlignment) {
                    case TOP_START:
                        childLeft = paddingLeft + marginLeft;
                        childTop = paddingTop + marginTop;
                        break;
                    case TOP_CENTER:
                        childLeft = paddingLeft + (contentWidth - childWidth - marginLeft - marginRight) / 2 + marginLeft;
                        childTop = paddingTop + marginTop;
                        break;
                    case TOP_END:
                        childLeft = width - paddingRight - childWidth - marginRight;
                        childTop = paddingTop + marginTop;
                        break;
                    case CENTER_START:
                        childLeft = paddingLeft + marginLeft;
                        childTop = paddingTop + (contentHeight - childHeight - marginTop - marginBottom) / 2 + marginTop;
                        break;
                    case CENTER:
                        childLeft = paddingLeft + (contentWidth - childWidth - marginLeft - marginRight) / 2 + marginLeft;
                        childTop = paddingTop + (contentHeight - childHeight - marginTop - marginBottom) / 2 + marginTop;
                        break;
                    case CENTER_END:
                        childLeft = width - paddingRight - childWidth - marginRight;
                        childTop = paddingTop + (contentHeight - childHeight - marginTop - marginBottom) / 2 + marginTop;
                        break;
                    case BOTTOM_START:
                        childLeft = paddingLeft + marginLeft;
                        childTop = height - paddingBottom - childHeight - marginBottom;
                        break;
                    case BOTTOM_CENTER:
                        childLeft = paddingLeft + (contentWidth - childWidth - marginLeft - marginRight) / 2 + marginLeft;
                        childTop = height - paddingBottom - childHeight - marginBottom;
                        break;
                    case BOTTOM_END:
                        childLeft = width - paddingRight - childWidth - marginRight;
                        childTop = height - paddingBottom - childHeight - marginBottom;
                        break;
                }

                child.layout(childLeft, childTop, childLeft + childWidth, childTop + childHeight);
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