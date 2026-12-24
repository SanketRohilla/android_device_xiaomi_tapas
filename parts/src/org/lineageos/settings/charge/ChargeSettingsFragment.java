/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.charge;

import android.os.Bundle;

import androidx.preference.Preference;
import androidx.preference.PreferenceFragmentCompat;
import androidx.preference.SwitchPreferenceCompat;

import org.lineageos.settings.Constants;
import org.lineageos.settings.R;
import org.lineageos.settings.utils.FileUtils;

public class ChargeSettingsFragment extends PreferenceFragmentCompat
        implements Preference.OnPreferenceChangeListener {

    private SwitchPreferenceCompat mBypassPref;

    @Override
    public void onCreatePreferences(Bundle savedInstanceState, String rootKey) {
        getPreferenceManager().setStorageDeviceProtected();
        setPreferencesFromResource(R.xml.charge_settings, rootKey);

        mBypassPref = findPreference(Constants.PREF_BYPASS_CHARGING);
        if (mBypassPref != null) {
            mBypassPref.setEnabled(FileUtils.isFileWritable(Constants.INPUT_SUSPEND_PATH));
            mBypassPref.setChecked(FileUtils.getDefaultPrefs(requireContext())
                    .getBoolean(Constants.PREF_BYPASS_CHARGING, false));
            mBypassPref.setOnPreferenceChangeListener(this);
        }
    }

    @Override
    public void onResume() {
        super.onResume();
        if (mBypassPref != null) {
            mBypassPref.setChecked(FileUtils.getDefaultPrefs(requireContext())
                    .getBoolean(Constants.PREF_BYPASS_CHARGING, false));
        }
    }

    @Override
    public boolean onPreferenceChange(Preference preference, Object newValue) {
        if (!Constants.PREF_BYPASS_CHARGING.equals(preference.getKey())) {
            return false;
        }
        final boolean enabled = Boolean.TRUE.equals(newValue);
        if (FileUtils.writeLine(Constants.INPUT_SUSPEND_PATH, enabled ? "1" : "0")) {
            FileUtils.getDefaultPrefs(requireContext())
                    .edit()
                    .putBoolean(Constants.PREF_BYPASS_CHARGING, enabled)
                    .apply();
            return true;
        }
        return false;
    }
}
