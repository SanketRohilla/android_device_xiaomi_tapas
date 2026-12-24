/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.display;

import android.app.ActivityTaskManager;
import android.app.TaskStackListener;
import android.app.Service;
import android.content.BroadcastReceiver;
import android.content.ContentResolver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.SharedPreferences;
import android.os.IBinder;
import android.os.RemoteException;
import android.provider.Settings;
import android.util.Log;

import org.lineageos.settings.Constants;
import org.lineageos.settings.utils.FileUtils;

public class RefreshRateService extends Service {

    private static final String TAG = "RefreshRateService";

    private static final String KEY_SAVED_MIN = "saved_baseline_min_hz";
    private static final String KEY_SAVED_PEAK = "saved_baseline_peak_hz";
    private static final String KEY_OVERRIDE_ACTIVE = "override_active";

    private SharedPreferences mPrefs;
    private String mCurrentPkg = "";
    private boolean mScreenOn = true;

    private final TaskStackListener mTaskListener = new TaskStackListener() {
        @Override
        public void onTaskStackChanged() {
            try {
                final ActivityTaskManager.RootTaskInfo info =
                        ActivityTaskManager.getService().getFocusedRootTaskInfo();
                if (info != null && info.topActivity != null) {
                    final String pkg = info.topActivity.getPackageName();
                    if (!pkg.equals(mCurrentPkg)) {
                        mCurrentPkg = pkg;
                        applyForCurrentApp();
                    }
                }
            } catch (RemoteException e) {
                Log.w(TAG, "Failed to query focused root task", e);
            }
        }
    };

    private final BroadcastReceiver mScreenReceiver = new BroadcastReceiver() {
        @Override
        public void onReceive(Context context, Intent intent) {
            if (Intent.ACTION_SCREEN_OFF.equals(intent.getAction())) {
                mScreenOn = false;
                restoreBaselineIfActive();
            } else if (Intent.ACTION_SCREEN_ON.equals(intent.getAction())) {
                mScreenOn = true;
                applyForCurrentApp();
            }
        }
    };

    @Override
    public void onCreate() {
        super.onCreate();
        mPrefs = FileUtils.getNamedPrefs(this, Constants.PREFS_REFRESH_RATE);
        try {
            ActivityTaskManager.getService().registerTaskStackListener(mTaskListener);
        } catch (RemoteException e) {
            Log.e(TAG, "Failed to register TaskStackListener", e);
        }
        final IntentFilter filter = new IntentFilter();
        filter.addAction(Intent.ACTION_SCREEN_OFF);
        filter.addAction(Intent.ACTION_SCREEN_ON);
        registerReceiver(mScreenReceiver, filter);
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        return START_STICKY;
    }

    @Override
    public void onDestroy() {
        super.onDestroy();
        try {
            ActivityTaskManager.getService().unregisterTaskStackListener(mTaskListener);
        } catch (RemoteException e) {
            Log.w(TAG, "Failed to unregister TaskStackListener", e);
        }
        unregisterReceiver(mScreenReceiver);
        restoreBaselineIfActive();
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    private void applyForCurrentApp() {
        if (!mScreenOn || mCurrentPkg.isEmpty()) {
            return;
        }
        final float targetHz = mPrefs.getFloat(mCurrentPkg, 0f);
        if (targetHz <= 0f) {
            restoreBaselineIfActive();
            return;
        }

        final ContentResolver cr = getContentResolver();
        if (!mPrefs.getBoolean(KEY_OVERRIDE_ACTIVE, false)) {
            final float curMin = Settings.System.getFloat(cr, Settings.System.MIN_REFRESH_RATE, 60f);
            final float curPeak = Settings.System.getFloat(cr, Settings.System.PEAK_REFRESH_RATE, 120f);
            mPrefs.edit()
                    .putFloat(KEY_SAVED_MIN, curMin)
                    .putFloat(KEY_SAVED_PEAK, curPeak)
                    .putBoolean(KEY_OVERRIDE_ACTIVE, true)
                    .apply();
        }
        Settings.System.putFloat(cr, Settings.System.MIN_REFRESH_RATE, targetHz);
        Settings.System.putFloat(cr, Settings.System.PEAK_REFRESH_RATE, targetHz);
    }

    private void restoreBaselineIfActive() {
        if (!mPrefs.getBoolean(KEY_OVERRIDE_ACTIVE, false)) {
            return;
        }
        final ContentResolver cr = getContentResolver();
        final float minHz = mPrefs.getFloat(KEY_SAVED_MIN, 60f);
        final float peakHz = mPrefs.getFloat(KEY_SAVED_PEAK, 120f);
        Settings.System.putFloat(cr, Settings.System.MIN_REFRESH_RATE, minHz);
        Settings.System.putFloat(cr, Settings.System.PEAK_REFRESH_RATE, peakHz);
        mPrefs.edit().putBoolean(KEY_OVERRIDE_ACTIVE, false).apply();
    }
}
