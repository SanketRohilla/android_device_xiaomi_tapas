/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings;

public final class Constants {

    private Constants() {}

    // Display sysfs (mi_disp_k73)
    public static final String DISP_PARAM_PATH = "/sys/class/mi_display/disp-DSI-0/disp_param";
    public static final String DISP_DC_ON = "8 1";
    public static final String DISP_DC_OFF = "8 0";
    public static final String DISP_HBM_ON = "1 1";
    public static final String DISP_HBM_OFF = "1 0";

    // Thermal sysfs (mi_thermald thermal_message)
    public static final String THERMAL_SCONFIG_PATH = "/sys/class/thermal/thermal_message/sconfig";
    public static final int THERMAL_DEFAULT = 0;
    public static final int THERMAL_DIALER = 8;
    public static final int THERMAL_GAMING = 9;
    public static final int THERMAL_BENCHMARK = 10;
    public static final int THERMAL_BROWSER = 11;
    public static final int THERMAL_CAMERA = 12;
    public static final int THERMAL_VIDEO = 13;
    public static final int THERMAL_VIDEOCHAT = 14;
    public static final int THERMAL_NAVIGATION = 19;
    public static final int THERMAL_HIGH_PERF = 20;

    // Charging sysfs (nopmi_chg / qcom-battery)
    public static final String INPUT_SUSPEND_PATH = "/sys/class/qcom-battery/input_suspend";
    public static final String FASTCHARGE_MODE_PATH = "/sys/class/power_supply/battery/fastcharge_mode";

    // KProfiles sysfs
    public static final String[] KPROFILES_PATHS = {
        "/sys/kernel/kprofiles/kp_mode",
        "/sys/module/kprofiles/parameters/kp_mode"
    };
    public static final String PREF_KPROFILES_MODE = "kprofiles_mode";

    // Touch ioctl modes (/dev/xiaomi-touch -> enum MODE_TYPE)
    public static final int TOUCH_MODE_GAME = 0;
    public static final int TOUCH_MODE_UP_THRESHOLD = 2;
    public static final int TOUCH_MODE_EDGE_FILTER = 7;
    public static final int TOUCH_MODE_REPORT_RATE = 9;
    public static final int TOUCH_MODE_DOUBLETAP = 14;

    // Preference keys
    public static final String PREF_DC_DIMMING = "dc_dimming";
    public static final String PREF_HBM = "hbm";
    public static final String PREF_BYPASS_CHARGING = "bypass_charging";
    public static final String PREF_TOUCH_GAME_MODE = "touch_game_mode";
    public static final String PREF_TOUCH_SENSITIVITY = "touch_sensitivity";
    public static final String PREF_TOUCH_EDGE_FILTER = "touch_edge_filter";

    // Named preference stores
    public static final String PREFS_THERMAL = "thermal_app_profiles";
    public static final String PREFS_REFRESH_RATE = "refresh_rate_app_profiles";
}
