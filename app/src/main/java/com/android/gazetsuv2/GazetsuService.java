package com.android.gazetsuv2;

import android.app.Service;
import android.content.Intent;
import android.content.res.Configuration;
import android.graphics.PixelFormat;
import android.os.Build;
import android.os.IBinder;
import android.util.Log;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;
import android.widget.Toast;

import com.android.gazetsuv2.motion.Animate;

public class GazetsuService extends Service {
    private WindowManager wm;
    private WindowManager.LayoutParams params;
    private  GazetsuView r;


    public GazetsuService() {
        Toast.makeText(this, "Mod menu created", Toast.LENGTH_SHORT).show();
    }

    @Override
    public void onCreate() {
        super.onCreate();

        Toast.makeText(this, "Mod menu showing", Toast.LENGTH_SHORT).show();

        // window manager untuk nnati kita bisa
        // menambahkan view ke layar
        wm = (WindowManager) getSystemService(WINDOW_SERVICE);

        int type = (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) ?
                WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY : WindowManager.LayoutParams.TYPE_PHONE;
        params = new  WindowManager.LayoutParams(
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.WRAP_CONTENT,
                type,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
                PixelFormat.TRANSLUCENT
        );

        params.height = 250;
        params.width = 250;
        params.gravity = Gravity.TOP | Gravity.START;
        params.x = 20;
        params.y = 10;

        Toast.makeText(this, "making a mod menu", Toast.LENGTH_SHORT).show();
        r = new GazetsuView(this, wm, params);
        r.setListener(new GazetsuView.Listener() {
            @Override
            public void onClose() {
                stopSelf();
            }
        });
        r.getRootView().setAlpha(0f);
        wm.addView(r.getRootView(), params);
        r.getRootView().post(()->{
            r.getRootView().setAlpha(1f);
            Animate.slideInLeft(r.getRootView())
                    .decelerate()
                    .delay(100)
                    .start();

        });


    }
    @Override
    public IBinder onBind(Intent intent) {

        return null;
    }

    @Override
    public void onDestroy() {
        super.onDestroy();

        String LOG_TAG= "GAZETSU-LOG";

        Log.d(LOG_TAG, "Service onDestroy");

        try {
            if (wm != null && r != null) {
                View rootView = r.getRootView();
                if (rootView != null) {
                    wm.removeView(rootView);  // ← Pakai removeView, lebih aman
                }
            }
        } catch (Exception e) {
            Log.e(LOG_TAG, "Error removing view", e);
        } finally {
            r = null;
            wm = null;
        }


    }


}