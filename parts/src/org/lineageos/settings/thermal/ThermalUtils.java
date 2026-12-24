/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.thermal;

import android.content.Context;
import android.content.SharedPreferences;

import org.lineageos.settings.Constants;
import org.lineageos.settings.utils.FileUtils;

public final class ThermalUtils {

    public static final int[] PROFILE_IDS = {
            Constants.THERMAL_DEFAULT,
            Constants.THERMAL_DIALER,
            Constants.THERMAL_GAMING,
            Constants.THERMAL_BENCHMARK,
            Constants.THERMAL_BROWSER,
            Constants.THERMAL_CAMERA,
            Constants.THERMAL_VIDEO,
            Constants.THERMAL_VIDEOCHAT,
            Constants.THERMAL_NAVIGATION,
            Constants.THERMAL_HIGH_PERF,
    };

    private ThermalUtils() {}

    public static int getAppProfile(Context context, String packageName) {
        final SharedPreferences prefs = FileUtils.getNamedPrefs(context, Constants.PREFS_THERMAL);
        return prefs.getInt(packageName, Constants.THERMAL_DEFAULT);
    }

    public static void setAppProfile(Context context, String packageName, int profileId) {
        final SharedPreferences.Editor editor =
                FileUtils.getNamedPrefs(context, Constants.PREFS_THERMAL).edit();
        if (profileId == Constants.THERMAL_DEFAULT) {
            editor.remove(packageName);
        } else {
            editor.putInt(packageName, profileId);
        }
        editor.apply();
    }

    public static void applyProfile(int profileId) {
        FileUtils.writeLine(Constants.THERMAL_SCONFIG_PATH, String.valueOf(profileId));
    }
}
