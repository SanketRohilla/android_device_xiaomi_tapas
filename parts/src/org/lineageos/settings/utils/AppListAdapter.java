/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.utils;

import android.content.Context;
import android.content.Intent;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageManager;
import android.content.pm.ResolveInfo;
import android.graphics.drawable.Drawable;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.ImageView;
import android.widget.TextView;

import androidx.annotation.NonNull;
import androidx.recyclerview.widget.RecyclerView;

import org.lineageos.settings.R;

import java.text.Collator;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/** Shared RecyclerView adapter for per-app configuration lists. */
public class AppListAdapter extends RecyclerView.Adapter<AppListAdapter.ViewHolder> {

    public interface Callback {
        String getSummary(String packageName);
        void onAppClicked(AppEntry entry, int position);
    }

    public static final class AppEntry {
        public final String packageName;
        public final String label;
        public final Drawable icon;

        public AppEntry(String packageName, String label, Drawable icon) {
            this.packageName = packageName;
            this.label = label;
            this.icon = icon;
        }
    }

    private final List<AppEntry> mItems;
    private final Callback mCallback;

    public AppListAdapter(List<AppEntry> items, Callback callback) {
        mItems = items;
        mCallback = callback;
    }

    public static List<AppEntry> loadLaunchableApps(Context context) {
        final PackageManager pm = context.getPackageManager();
        final Intent mainIntent = new Intent(Intent.ACTION_MAIN, null);
        mainIntent.addCategory(Intent.CATEGORY_LAUNCHER);

        final List<ResolveInfo> resolved = pm.queryIntentActivities(mainIntent, 0);
        final Set<String> seen = new HashSet<>();
        final List<AppEntry> entries = new ArrayList<>();

        for (ResolveInfo info : resolved) {
            if (info.activityInfo == null || info.activityInfo.applicationInfo == null) {
                continue;
            }
            final ApplicationInfo appInfo = info.activityInfo.applicationInfo;
            if (!seen.add(appInfo.packageName)) {
                continue;
            }
            final String label = String.valueOf(appInfo.loadLabel(pm));
            final Drawable icon = appInfo.loadIcon(pm);
            entries.add(new AppEntry(appInfo.packageName, label, icon));
        }

        final Collator collator = Collator.getInstance();
        Collections.sort(entries, (a, b) -> collator.compare(a.label, b.label));
        return entries;
    }

    @NonNull
    @Override
    public ViewHolder onCreateViewHolder(@NonNull ViewGroup parent, int viewType) {
        final View view = LayoutInflater.from(parent.getContext())
                .inflate(R.layout.item_app_profile, parent, false);
        return new ViewHolder(view);
    }

    @Override
    public void onBindViewHolder(@NonNull ViewHolder holder, int position) {
        final AppEntry entry = mItems.get(position);
        holder.icon.setImageDrawable(entry.icon);
        holder.title.setText(entry.label);
        holder.summary.setText(mCallback.getSummary(entry.packageName));
        holder.itemView.setOnClickListener(v -> {
            final int adapterPos = holder.getBindingAdapterPosition();
            if (adapterPos != RecyclerView.NO_POSITION) {
                mCallback.onAppClicked(mItems.get(adapterPos), adapterPos);
            }
        });
    }

    @Override
    public int getItemCount() {
        return mItems.size();
    }

    public static class ViewHolder extends RecyclerView.ViewHolder {
        final ImageView icon;
        final TextView title;
        final TextView summary;

        ViewHolder(@NonNull View itemView) {
            super(itemView);
            icon = itemView.findViewById(R.id.app_icon);
            title = itemView.findViewById(R.id.app_name);
            summary = itemView.findViewById(R.id.app_summary);
        }
    }
}
