package com.android.gazetsuv2;

import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.provider.Settings;

public class GazetsuLogic {

    static void Start(Context ctx) {
        if (!cekIzin(ctx)){
            getPermission(ctx);

        } else {
            ctx.startService(new Intent(ctx, GazetsuService.class));
        }



    }

    private static boolean cekIzin(Context ctx) {
        return Build.VERSION.SDK_INT < Build.VERSION_CODES.M || Settings.canDrawOverlays(ctx);
    }

    // get permission
    // dapatkan izin
    private static void getPermission(Context ctx){
        ctx.startActivity(new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION).setData(Uri.parse("package:" + ctx.getPackageName())));
    }



}
