/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.display;

import android.content.Intent;
import android.content.SharedPreferences;
import android.os.Bundle;

import androidx.preference.Preference;
import androidx.preference.PreferenceFragmentCompat;
import androidx.preference.SwitchPreferenceCompat;

import org.lineageos.settings.Constants;
import org.lineageos.settings.R;
import org.lineageos.settings.utils.FileUtils;

public class DisplaySettingsFragment extends PreferenceFragmentCompat
        implements Preference.OnPreferenceChangeListener {

    private SwitchPreferenceCompat mDcDimmingPref;
    private SwitchPreferenceCompat mHbmPref;

    @Override
    public void onCreatePreferences(Bundle savedInstanceState, String rootKey) {
        getPreferenceManager().setStorageDeviceProtected();
        setPreferencesFromResource(R.xml.display_settings, rootKey);

        final SharedPreferences prefs = FileUtils.getDefaultPrefs(requireContext());
        final boolean nodeWritable = FileUtils.isFileWritable(Constants.DISP_PARAM_PATH);

        mDcDimmingPref = findPreference(Constants.PREF_DC_DIMMING);
        if (mDcDimmingPref != null) {
            mDcDimmingPref.setEnabled(nodeWritable);
            mDcDimmingPref.setChecked(prefs.getBoolean(Constants.PREF_DC_DIMMING, false));
            mDcDimmingPref.setOnPreferenceChangeListener(this);
        }

        mHbmPref = findPreference(Constants.PREF_HBM);
        if (mHbmPref != null) {
            mHbmPref.setEnabled(nodeWritable);
            mHbmPref.setChecked(prefs.getBoolean(Constants.PREF_HBM, false));
            mHbmPref.setOnPreferenceChangeListener(this);
        }

        final Preference refreshPref = findPreference("per_app_refresh_rate");
        if (refreshPref != null) {
            refreshPref.setOnPreferenceClickListener(p -> {
                startActivity(new Intent(requireContext(), RefreshRateActivity.class));
                return true;
            });
        }
    }

    @Override
    public void onResume() {
        super.onResume();
        final SharedPreferences prefs = FileUtils.getDefaultPrefs(requireContext());
        if (mDcDimmingPref != null) {
            mDcDimmingPref.setChecked(prefs.getBoolean(Constants.PREF_DC_DIMMING, false));
        }
        if (mHbmPref != null) {
            mHbmPref.setChecked(prefs.getBoolean(Constants.PREF_HBM, false));
        }
    }

    @Override
    public boolean onPreferenceChange(Preference preference, Object newValue) {
        final boolean enabled = Boolean.TRUE.equals(newValue);
        final String key = preference.getKey();

        if (Constants.PREF_DC_DIMMING.equals(key)) {
            if (FileUtils.writeLine(Constants.DISP_PARAM_PATH,
                    enabled ? Constants.DISP_DC_ON : Constants.DISP_DC_OFF)) {
                FileUtils.getDefaultPrefs(requireContext())
                        .edit()
                        .putBoolean(Constants.PREF_DC_DIMMING, enabled)
                        .apply();
                return true;
            }
            return false;
        }

        if (Constants.PREF_HBM.equals(key)) {
            if (FileUtils.writeLine(Constants.DISP_PARAM_PATH,
                    enabled ? Constants.DISP_HBM_ON : Constants.DISP_HBM_OFF)) {
                FileUtils.getDefaultPrefs(requireContext())
                        .edit()
                        .putBoolean(Constants.PREF_HBM, enabled)
                        .apply();
                return true;
            }
            return false;
        }

        return false;
    }
}
