package com.android.gazetsuv2;

public class GazetsuCpp {

    static {
        System.loadLibrary("gazetsu");
    }

    public static native String SayHello();
    public static native void onUnlimited(boolean isActive);

}
