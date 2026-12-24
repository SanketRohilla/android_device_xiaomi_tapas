/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.touch;

import android.util.Log;

import org.lineageos.settings.Constants;

public final class XiaomiTouchNative {

    private static final String TAG = "XiaomiTouchNative";
    private static boolean sLoaded = false;

    public static final int CMD_GET_CUR_VALUE = 1;
    public static final int CMD_GET_DEF_VALUE = 2;
    public static final int CMD_GET_MIN_VALUE = 3;
    public static final int CMD_GET_MAX_VALUE = 4;

    static {
        try {
            System.loadLibrary("xiaomi_touch_jni");
            sLoaded = true;
        } catch (UnsatisfiedLinkError e) {
            Log.e(TAG, "Failed to load libxiaomi_touch_jni", e);
        }
    }

    private XiaomiTouchNative() {}

    public static boolean isAvailable() {
        return sLoaded;
    }

    public static int setModeValue(int mode, int value) {
        return sLoaded ? nativeSetModeValue(mode, value) : -1;
    }

    public static int getModeValue(int mode, int cmd) {
        return sLoaded ? nativeGetModeValue(mode, cmd) : -1;
    }

    public static int resetMode(int mode) {
        return sLoaded ? nativeResetMode(mode) : -1;
    }

    public static void setGameMode(boolean enabled) {
        setModeValue(Constants.TOUCH_MODE_GAME, enabled ? 1 : 0);
        setModeValue(Constants.TOUCH_MODE_REPORT_RATE, enabled ? 1 : 0);
    }

    private static native int nativeSetModeValue(int mode, int value);
    private static native int nativeGetModeValue(int mode, int cmd);
    private static native int nativeResetMode(int mode);
}
