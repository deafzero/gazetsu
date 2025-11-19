package com.android.gazetsuv2;

import android.content.Context;
import android.graphics.Color;
import android.graphics.Typeface;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.TextView;
import android.widget.Toast;

import com.android.gazetsuv2.helper.ColorHelper;
import com.android.gazetsuv2.motion.Animate;
import com.android.gazetsuv2.screen.AppleSwitch;
//import com.android.gazetsuv2.screen.Box;
import com.android.gazetsuv2.screen.Column;
import com.android.gazetsuv2.screen.Divider;
import com.android.gazetsuv2.screen.IconButton;
import com.android.gazetsuv2.screen.ModernText;
import com.android.gazetsuv2.screen.Modifier;
import com.android.gazetsuv2.screen.Row;
import com.android.gazetsuv2.screen.Spacer;

public class GazetsuView {


    final private Column rootView;
    public Listener listener;
    public interface Listener {
        void onClose();
    }

    public GazetsuView(Context ctx, WindowManager wm, WindowManager.LayoutParams params ) {
        String[] features = {"unlimited all"};

        // Column - TANPA double curly braces
        rootView = new Column(ctx);
        rootView.setVerticalArrangement(Column.VerticalArrangement.SPACE_AROUND);
        rootView.setHorizontalAlignment(Column.HorizontalAlignment.CENTER);

        Toast.makeText(ctx, "Column created", Toast.LENGTH_SHORT).show();

        Modifier.of(rootView)
                .backgroundWithBorder(Color.BLACK, Color.RED, 2, 5)
                .paddingDp(15, 0, 15,0);

        Toast.makeText(ctx, "Modifier applied", Toast.LENGTH_SHORT).show();

        // add a close button
        Row forButton = new Row(ctx);
        forButton.setHorizontalArrangement(Row.HorizontalArrangement.END);
        Modifier.of(forButton).fillMaxWidth();

        Toast.makeText(ctx, "Row created", Toast.LENGTH_SHORT).show();

        // add icon button close
        IconButton icon = IconButton.outlined(ctx, "❌", Color.DKGRAY);
        icon.setPressedScale(.9f);
        icon.setButtonSize(IconButton.ButtonSize.SMALL);
        icon.setOnClickListener((v -> {
            if(listener != null ) {
                listener.onClose();
            }
        }));

        forButton.addView(icon);
        rootView.addView(forButton);

        Toast.makeText(ctx, "Button added", Toast.LENGTH_SHORT).show();

        // add to rootView
        for (String f : features) {

            // wrapper for any feature. right?
            Row wrapper = new Row(ctx);
            wrapper.setVerticalAlignment(Row.VerticalAlignment.CENTER);
            wrapper.setHorizontalArrangement(Row.HorizontalArrangement.SPACE_BETWEEN);
            Modifier.of(wrapper)
                    .backgroundWithBorder(Color.TRANSPARENT, Color.TRANSPARENT, 0, 7)
                    .fillMaxWidth()
                    .heightDp(40);

            // switch button
            AppleSwitch onOffButton = new AppleSwitch(ctx);
            onOffButton.setColorOn(Color.RED);
            onOffButton.setOnCheckedChangeListener((obj, isChecked)  -> {
                GazetsuCpp.onUnlimited(isChecked);
            });

            // text view
            TextView feature = new TextView(ctx);
            feature.setText(f);
            feature.setTypeface(Typeface.MONOSPACE);
            feature.setTextColor(Color.RED);
            feature.setTextSize(20);

            // add to wrapper layout
            wrapper.addView(feature);
            wrapper.addView(onOffButton);

            rootView.addView(wrapper);
        }

        Toast.makeText(ctx, "Features added", Toast.LENGTH_SHORT).show();

        // spacer
        rootView.addView(Spacer.heightDp(ctx, 65));

        // add divider
        Divider close = new Divider(ctx);
        close.setDividerColor(Color.GRAY);
        close.setOrientation(Divider.Orientation.HORIZONTAL);
        close.setThicknessDp(3);
        Modifier.of(close).widthDp(70);

        rootView.addView(close);

        Toast.makeText(ctx, "Divider added", Toast.LENGTH_SHORT).show();

        rootView.setOnTouchListener(new View.OnTouchListener() {
            private int initialX;
            private int initialY;
            private float initialTouchX;
            private float initialTouchY;
            @Override
            public boolean onTouch(View v, MotionEvent event) {
                switch (event.getAction()) {
                    case MotionEvent.ACTION_DOWN:
                        initialX = params.x;
                        initialY = params.y;
                        initialTouchX = event.getRawX();
                        initialTouchY = event.getRawY();
                        return true;
                    case MotionEvent.ACTION_MOVE:
                        params.x = initialX + (int)(event.getRawX() - initialTouchX);
                        params.y = initialY + (int)(event.getRawY() - initialTouchY);
                        wm.updateViewLayout(rootView, params);
                        return true;
                }
                return false;
            }
        });

        Toast.makeText(ctx, "View completed!", Toast.LENGTH_SHORT).show();
    }
    public void setListener(Listener listener) {
        this.listener = listener;
    }

    public View getRootView() {
        return (View) rootView;
    }
}
