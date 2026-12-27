/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.kprofiles;

import android.os.Bundle;

import androidx.preference.ListPreference;
import androidx.preference.Preference;
import androidx.preference.PreferenceFragmentCompat;

import org.lineageos.settings.Constants;
import org.lineageos.settings.R;
import org.lineageos.settings.utils.FileUtils;

public class KProfilesSettingsFragment extends PreferenceFragmentCompat
        implements Preference.OnPreferenceChangeListener {

    private ListPreference mModePref;

    @Override
    public void onCreatePreferences(Bundle savedInstanceState, String rootKey) {
        getPreferenceManager().setStorageDeviceProtected();
        setPreferencesFromResource(R.xml.kprofiles_settings, rootKey);

        mModePref = findPreference(Constants.PREF_KPROFILES_MODE);
        if (mModePref != null) {
            final boolean supported = KProfilesUtils.isSupported();
            mModePref.setEnabled(supported);
            if (supported) {
                final String current = KProfilesUtils.readMode();
                final String value = current != null ? current
                        : FileUtils.getDefaultPrefs(requireContext())
                                .getString(Constants.PREF_KPROFILES_MODE, "0");
                mModePref.setValue(value);
                mModePref.setSummary(mModePref.getEntry());
                mModePref.setOnPreferenceChangeListener(this);
            } else {
                mModePref.setSummary(R.string.kprofiles_unsupported_summary);
            }
        }
    }

    @Override
    public boolean onPreferenceChange(Preference preference, Object newValue) {
        if (!Constants.PREF_KPROFILES_MODE.equals(preference.getKey())) {
            return false;
        }
        final String mode = String.valueOf(newValue);
        if (KProfilesUtils.writeModeIfSupported(mode)) {
            FileUtils.getDefaultPrefs(requireContext())
                    .edit()
                    .putString(Constants.PREF_KPROFILES_MODE, mode)
                    .apply();
            final int idx = mModePref.findIndexOfValue(mode);
            if (idx >= 0) {
                mModePref.setSummary(mModePref.getEntries()[idx]);
            }
            return true;
        }
        return false;
    }
}
