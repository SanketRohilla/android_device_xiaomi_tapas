/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.thermal;

import android.app.AlertDialog;
import android.os.Bundle;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.fragment.app.Fragment;
import androidx.recyclerview.widget.LinearLayoutManager;
import androidx.recyclerview.widget.RecyclerView;

import com.android.settingslib.collapsingtoolbar.CollapsingToolbarBaseActivity;

import org.lineageos.settings.R;
import org.lineageos.settings.utils.AppListAdapter;

public class ThermalSettingsActivity extends CollapsingToolbarBaseActivity {

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        if (savedInstanceState == null) {
            getSupportFragmentManager()
                    .beginTransaction()
                    .replace(com.android.settingslib.collapsingtoolbar.R.id.content_frame,
                            new ThermalSettingsFragment())
                    .commit();
        }
    }

    public static class ThermalSettingsFragment extends Fragment
            implements AppListAdapter.Callback {

        private AppListAdapter mAdapter;
        private String[] mLabels;

        @Nullable
        @Override
        public View onCreateView(@NonNull LayoutInflater inflater,
                                 @Nullable ViewGroup container,
                                 @Nullable Bundle savedInstanceState) {
            return inflater.inflate(R.layout.fragment_app_list, container, false);
        }

        @Override
        public void onViewCreated(@NonNull View view, @Nullable Bundle savedInstanceState) {
            super.onViewCreated(view, savedInstanceState);
            mLabels = getResources().getStringArray(R.array.thermal_profile_entries);

            final RecyclerView rv = view.findViewById(R.id.app_list);
            rv.setLayoutManager(new LinearLayoutManager(requireContext()));
            mAdapter = new AppListAdapter(
                    AppListAdapter.loadLaunchableApps(requireContext()), this);
            rv.setAdapter(mAdapter);
        }

        @Override
        public String getSummary(String packageName) {
            final int id = ThermalUtils.getAppProfile(requireContext(), packageName);
            for (int i = 0; i < ThermalUtils.PROFILE_IDS.length; i++) {
                if (ThermalUtils.PROFILE_IDS[i] == id) {
                    return mLabels[i];
                }
            }
            return mLabels[0];
        }

        @Override
        public void onAppClicked(AppListAdapter.AppEntry entry, int position) {
            final int currentId = ThermalUtils.getAppProfile(requireContext(), entry.packageName);
            int checked = 0;
            for (int i = 0; i < ThermalUtils.PROFILE_IDS.length; i++) {
                if (ThermalUtils.PROFILE_IDS[i] == currentId) {
                    checked = i;
                    break;
                }
            }

            new AlertDialog.Builder(requireContext())
                    .setTitle(entry.label)
                    .setSingleChoiceItems(mLabels, checked, (dialog, which) -> {
                        ThermalUtils.setAppProfile(requireContext(), entry.packageName,
                                ThermalUtils.PROFILE_IDS[which]);
                        mAdapter.notifyItemChanged(position);
                        dialog.dismiss();
                    })
                    .setNegativeButton(android.R.string.cancel, null)
                    .show();
        }
    }
}
