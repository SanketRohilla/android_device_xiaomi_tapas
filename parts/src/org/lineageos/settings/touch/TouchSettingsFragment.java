/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.touch;

import android.content.SharedPreferences;
import android.os.Bundle;
import android.provider.Settings;

import androidx.preference.Preference;
import androidx.preference.PreferenceFragmentCompat;
import androidx.preference.SeekBarPreference;
import androidx.preference.SwitchPreferenceCompat;

import org.lineageos.settings.Constants;
import org.lineageos.settings.R;
import org.lineageos.settings.utils.FileUtils;

public class TouchSettingsFragment extends PreferenceFragmentCompat
        implements Preference.OnPreferenceChangeListener {

    private SwitchPreferenceCompat mGameModePref;
    private SwitchPreferenceCompat mDt2wPref;
    private SeekBarPreference mSensitivityPref;
    private SeekBarPreference mEdgeFilterPref;

    @Override
    public void onCreatePreferences(Bundle savedInstanceState, String rootKey) {
        getPreferenceManager().setStorageDeviceProtected();
        setPreferencesFromResource(R.xml.touch_settings, rootKey);

        final SharedPreferences prefs = FileUtils.getDefaultPrefs(requireContext());
        final boolean touchAvailable = XiaomiTouchNative.isAvailable()
                && FileUtils.fileExists("/dev/xiaomi-touch");

        mGameModePref = findPreference(Constants.PREF_TOUCH_GAME_MODE);
        if (mGameModePref != null) {
            mGameModePref.setEnabled(touchAvailable);
            mGameModePref.setChecked(prefs.getBoolean(Constants.PREF_TOUCH_GAME_MODE, false));
            mGameModePref.setOnPreferenceChangeListener(this);
        }

        mSensitivityPref = findPreference(Constants.PREF_TOUCH_SENSITIVITY);
        if (mSensitivityPref != null) {
            setupSeekBar(mSensitivityPref, touchAvailable, prefs,
                    Constants.PREF_TOUCH_SENSITIVITY, Constants.TOUCH_MODE_UP_THRESHOLD, 0, 5);
        }

        mEdgeFilterPref = findPreference(Constants.PREF_TOUCH_EDGE_FILTER);
        if (mEdgeFilterPref != null) {
            setupSeekBar(mEdgeFilterPref, touchAvailable, prefs,
                    Constants.PREF_TOUCH_EDGE_FILTER, Constants.TOUCH_MODE_EDGE_FILTER, 0, 3);
        }

        mDt2wPref = findPreference("touch_dt2w");
        if (mDt2wPref != null) {
            mDt2wPref.setEnabled(touchAvailable);
            final boolean dt2w = Settings.Secure.getInt(requireContext().getContentResolver(),
                    Settings.Secure.DOUBLE_TAP_TO_WAKE, 0) != 0;
            mDt2wPref.setChecked(dt2w);
            mDt2wPref.setOnPreferenceChangeListener(this);
        }

        final Preference resetPref = findPreference("touch_reset");
        if (resetPref != null) {
            resetPref.setEnabled(touchAvailable);
            resetPref.setOnPreferenceClickListener(p -> {
                resetAllDefaults(prefs);
                return true;
            });
        }
    }

    private void setupSeekBar(SeekBarPreference pref, boolean available, SharedPreferences prefs,
                              String prefKey, int mode, int fallbackMin, int fallbackMax) {
        pref.setEnabled(available);
        int min = available ? XiaomiTouchNative.getModeValue(mode, XiaomiTouchNative.CMD_GET_MIN_VALUE) : fallbackMin;
        int max = available ? XiaomiTouchNative.getModeValue(mode, XiaomiTouchNative.CMD_GET_MAX_VALUE) : fallbackMax;
        int def = available ? XiaomiTouchNative.getModeValue(mode, XiaomiTouchNative.CMD_GET_DEF_VALUE) : fallbackMin;
        if (min < 0 || max <= min) {
            min = fallbackMin;
            max = fallbackMax;
            def = fallbackMin;
        }
        pref.setMin(min);
        pref.setMax(max);
        final int cur = prefs.getInt(prefKey, def);
        pref.setValue(Math.max(min, Math.min(max, cur)));
        pref.setOnPreferenceChangeListener(this);
    }

    private void resetAllDefaults(SharedPreferences prefs) {
        XiaomiTouchNative.resetMode(Constants.TOUCH_MODE_GAME);
        XiaomiTouchNative.resetMode(Constants.TOUCH_MODE_REPORT_RATE);
        XiaomiTouchNative.resetMode(Constants.TOUCH_MODE_UP_THRESHOLD);
        XiaomiTouchNative.resetMode(Constants.TOUCH_MODE_EDGE_FILTER);

        prefs.edit()
                .putBoolean(Constants.PREF_TOUCH_GAME_MODE, false)
                .remove(Constants.PREF_TOUCH_SENSITIVITY)
                .remove(Constants.PREF_TOUCH_EDGE_FILTER)
                .apply();

        if (mGameModePref != null) {
            mGameModePref.setChecked(false);
        }
        if (mSensitivityPref != null) {
            final int def = XiaomiTouchNative.getModeValue(
                    Constants.TOUCH_MODE_UP_THRESHOLD, XiaomiTouchNative.CMD_GET_DEF_VALUE);
            mSensitivityPref.setValue(Math.max(mSensitivityPref.getMin(), def));
        }
        if (mEdgeFilterPref != null) {
            final int def = XiaomiTouchNative.getModeValue(
                    Constants.TOUCH_MODE_EDGE_FILTER, XiaomiTouchNative.CMD_GET_DEF_VALUE);
            mEdgeFilterPref.setValue(Math.max(mEdgeFilterPref.getMin(), def));
        }
    }

    @Override
    public boolean onPreferenceChange(Preference preference, Object newValue) {
        final String key = preference.getKey();
        final SharedPreferences prefs = FileUtils.getDefaultPrefs(requireContext());

        if (Constants.PREF_TOUCH_GAME_MODE.equals(key)) {
            final boolean enabled = Boolean.TRUE.equals(newValue);
            XiaomiTouchNative.setGameMode(enabled);
            prefs.edit().putBoolean(key, enabled).apply();
            return true;
        }
        if (Constants.PREF_TOUCH_SENSITIVITY.equals(key) && newValue instanceof Integer) {
            final int val = (Integer) newValue;
            XiaomiTouchNative.setModeValue(Constants.TOUCH_MODE_UP_THRESHOLD, val);
            prefs.edit().putInt(key, val).apply();
            return true;
        }
        if (Constants.PREF_TOUCH_EDGE_FILTER.equals(key) && newValue instanceof Integer) {
            final int val = (Integer) newValue;
            XiaomiTouchNative.setModeValue(Constants.TOUCH_MODE_EDGE_FILTER, val);
            prefs.edit().putInt(key, val).apply();
            return true;
        }
        if ("touch_dt2w".equals(key)) {
            final boolean enabled = Boolean.TRUE.equals(newValue);
            Settings.Secure.putInt(requireContext().getContentResolver(),
                    Settings.Secure.DOUBLE_TAP_TO_WAKE, enabled ? 1 : 0);
            XiaomiTouchNative.setModeValue(Constants.TOUCH_MODE_DOUBLETAP, enabled ? 1 : 0);
            return true;
        }
        return false;
    }
}
