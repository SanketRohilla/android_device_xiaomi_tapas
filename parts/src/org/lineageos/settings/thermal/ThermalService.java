/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.thermal;

import android.app.ActivityTaskManager;
import android.app.Service;
import android.app.TaskStackListener;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.os.IBinder;
import android.os.RemoteException;
import android.util.Log;

import org.lineageos.settings.Constants;

public class ThermalService extends Service {

    private static final String TAG = "XiaomiThermalService";

    private String mCurrentPkg = "";
    private boolean mScreenOn = true;
    private int mAppliedProfile = -1;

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
                        updateThermalProfile();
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
                updateThermalProfile();
            } else if (Intent.ACTION_SCREEN_ON.equals(intent.getAction())) {
                mScreenOn = true;
                updateThermalProfile();
            }
        }
    };

    @Override
    public void onCreate() {
        super.onCreate();
        try {
            ActivityTaskManager.getService().registerTaskStackListener(mTaskListener);
        } catch (RemoteException e) {
            Log.e(TAG, "Failed to register TaskStackListener", e);
        }
        final IntentFilter filter = new IntentFilter();
        filter.addAction(Intent.ACTION_SCREEN_OFF);
        filter.addAction(Intent.ACTION_SCREEN_ON);
        registerReceiver(mScreenReceiver, filter);
        updateThermalProfile();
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
        ThermalUtils.applyProfile(Constants.THERMAL_DEFAULT);
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    private void updateThermalProfile() {
        final int target = (!mScreenOn || mCurrentPkg.isEmpty())
                ? Constants.THERMAL_DEFAULT
                : ThermalUtils.getAppProfile(this, mCurrentPkg);
        if (target != mAppliedProfile) {
            mAppliedProfile = target;
            ThermalUtils.applyProfile(target);
        }
    }
}
