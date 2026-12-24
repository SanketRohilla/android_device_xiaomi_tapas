/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.display;

import android.app.AlertDialog;
import android.content.SharedPreferences;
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

import org.lineageos.settings.Constants;
import org.lineageos.settings.R;
import org.lineageos.settings.utils.AppListAdapter;
import org.lineageos.settings.utils.FileUtils;

import java.util.List;

public class RefreshRateActivity extends CollapsingToolbarBaseActivity {

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        if (savedInstanceState == null) {
            getSupportFragmentManager()
                    .beginTransaction()
                    .replace(com.android.settingslib.collapsingtoolbar.R.id.content_frame,
                            new RefreshRateFragment())
                    .commit();
        }
    }

    public static class RefreshRateFragment extends Fragment implements AppListAdapter.Callback {

        private static final float[] RATE_VALUES = {0f, 60f, 90f, 120f};

        private SharedPreferences mPrefs;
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
            mPrefs = FileUtils.getNamedPrefs(requireContext(), Constants.PREFS_REFRESH_RATE);
            mLabels = getResources().getStringArray(R.array.refresh_rate_entries);

            final RecyclerView rv = view.findViewById(R.id.app_list);
            rv.setLayoutManager(new LinearLayoutManager(requireContext()));
            final List<AppListAdapter.AppEntry> apps =
                    AppListAdapter.loadLaunchableApps(requireContext());
            mAdapter = new AppListAdapter(apps, this);
            rv.setAdapter(mAdapter);
        }

        @Override
        public String getSummary(String packageName) {
            final float rate = mPrefs.getFloat(packageName, 0f);
            for (int i = 0; i < RATE_VALUES.length; i++) {
                if (Float.compare(rate, RATE_VALUES[i]) == 0) {
                    return mLabels[i];
                }
            }
            return mLabels[0];
        }

        @Override
        public void onAppClicked(AppListAdapter.AppEntry entry, int position) {
            final float current = mPrefs.getFloat(entry.packageName, 0f);
            int checked = 0;
            for (int i = 0; i < RATE_VALUES.length; i++) {
                if (Float.compare(current, RATE_VALUES[i]) == 0) {
                    checked = i;
                    break;
                }
            }

            new AlertDialog.Builder(requireContext())
                    .setTitle(entry.label)
                    .setSingleChoiceItems(mLabels, checked, (dialog, which) -> {
                        if (RATE_VALUES[which] == 0f) {
                            mPrefs.edit().remove(entry.packageName).apply();
                        } else {
                            mPrefs.edit().putFloat(entry.packageName, RATE_VALUES[which]).apply();
                        }
                        mAdapter.notifyItemChanged(position);
                        dialog.dismiss();
                    })
                    .setNegativeButton(android.R.string.cancel, null)
                    .show();
        }
    }
}
