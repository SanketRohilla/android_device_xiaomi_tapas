/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings;

import android.content.BroadcastReceiver;
import android.content.ContentResolver;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.database.ContentObserver;
import android.net.Uri;
import android.os.Handler;
import android.os.Looper;
import android.os.UserHandle;
import android.provider.Settings;
import android.util.Log;

import org.lineageos.settings.display.RefreshRateService;
import org.lineageos.settings.kprofiles.KProfilesUtils;
import org.lineageos.settings.thermal.ThermalService;
import org.lineageos.settings.touch.XiaomiTouchNative;
import org.lineageos.settings.utils.FileUtils;

public class BootCompletedReceiver extends BroadcastReceiver {

    private static final String TAG = "XiaomiPartsBoot";
    private static boolean sDt2wObserverRegistered = false;

    @Override
    public void onReceive(Context context, Intent intent) {
        final String action = intent != null ? intent.getAction() : null;
        if (!Intent.ACTION_LOCKED_BOOT_COMPLETED.equals(action)
                && !Intent.ACTION_BOOT_COMPLETED.equals(action)) {
            return;
        }

        Log.i(TAG, "Applying hardware preferences on " + action);
        final SharedPreferences prefs = FileUtils.getDefaultPrefs(context);

        // Restore Display DC Dimming; always clear temporary HBM on boot
        final boolean dcEnabled = prefs.getBoolean(Constants.PREF_DC_DIMMING, false);
        FileUtils.writeLine(Constants.DISP_PARAM_PATH,
                dcEnabled ? Constants.DISP_DC_ON : Constants.DISP_DC_OFF);
        prefs.edit().putBoolean(Constants.PREF_HBM, false).apply();
        FileUtils.writeLine(Constants.DISP_PARAM_PATH, Constants.DISP_HBM_OFF);

        // Safely reset bypass charging to 0 unless explicitly enabled
        final boolean bypassEnabled = prefs.getBoolean(Constants.PREF_BYPASS_CHARGING, false);
        if (!bypassEnabled) {
            FileUtils.writeLine(Constants.INPUT_SUSPEND_PATH, "0");
        } else {
            FileUtils.writeLine(Constants.INPUT_SUSPEND_PATH, "1");
        }

        // Restore KProfiles mode when kernel exposes KProfiles sysfs
        final String kpMode = prefs.getString(Constants.PREF_KPROFILES_MODE, "0");
        KProfilesUtils.writeModeIfSupported(kpMode);

        // Restore Touch settings
        final boolean gameMode = prefs.getBoolean(Constants.PREF_TOUCH_GAME_MODE, false);
        XiaomiTouchNative.setGameMode(gameMode);

        final int sensitivity = prefs.getInt(Constants.PREF_TOUCH_SENSITIVITY, -1);
        if (sensitivity >= 0) {
            XiaomiTouchNative.setModeValue(Constants.TOUCH_MODE_UP_THRESHOLD, sensitivity);
        }
        final int edgeFilter = prefs.getInt(Constants.PREF_TOUCH_EDGE_FILTER, -1);
        if (edgeFilter >= 0) {
            XiaomiTouchNative.setModeValue(Constants.TOUCH_MODE_EDGE_FILTER, edgeFilter);
        }

        // Sync DT2W with AOSP Setting
        syncDt2w(context);
        registerDt2wObserver(context.getApplicationContext());

        // Start foreground-app monitors once unlocked or boot completed
        context.startServiceAsUser(new Intent(context, ThermalService.class), UserHandle.SYSTEM);
        context.startServiceAsUser(new Intent(context, RefreshRateService.class), UserHandle.SYSTEM);
    }

    private static void syncDt2w(Context context) {
        final int enabled = Settings.Secure.getInt(
                context.getContentResolver(), Settings.Secure.DOUBLE_TAP_TO_WAKE, 0);
        XiaomiTouchNative.setModeValue(Constants.TOUCH_MODE_DOUBLETAP, enabled != 0 ? 1 : 0);
    }

    private static synchronized void registerDt2wObserver(Context appContext) {
        if (sDt2wObserverRegistered || appContext == null) {
            return;
        }
        final ContentResolver resolver = appContext.getContentResolver();
        final Uri uri = Settings.Secure.getUriFor(Settings.Secure.DOUBLE_TAP_TO_WAKE);
        resolver.registerContentObserver(uri, false,
                new ContentObserver(new Handler(Looper.getMainLooper())) {
                    @Override
                    public void onChange(boolean selfChange) {
                        syncDt2w(appContext);
                    }
                });
        sDt2wObserverRegistered = true;
    }
}
