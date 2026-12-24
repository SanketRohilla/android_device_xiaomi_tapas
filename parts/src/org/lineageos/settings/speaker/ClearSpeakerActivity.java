/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.speaker;

import android.content.Context;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;

import androidx.preference.Preference;
import androidx.preference.PreferenceFragmentCompat;
import androidx.preference.SwitchPreferenceCompat;

import com.android.settingslib.collapsingtoolbar.CollapsingToolbarBaseActivity;

import org.lineageos.settings.R;

public class ClearSpeakerActivity extends CollapsingToolbarBaseActivity {

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        if (savedInstanceState == null) {
            getSupportFragmentManager()
                    .beginTransaction()
                    .replace(com.android.settingslib.collapsingtoolbar.R.id.content_frame,
                            new ClearSpeakerFragment())
                    .commit();
        }
    }

    public static class ClearSpeakerFragment extends PreferenceFragmentCompat
            implements Preference.OnPreferenceChangeListener {

        private static final long CLEAN_DURATION_MS = 30_000L;
        private static final int SAMPLE_RATE = 48_000;
        private static final double TONE_HZ = 165.0;

        private final Handler mHandler = new Handler(Looper.getMainLooper());
        private final Runnable mStopTask = this::stopCleaning;

        private AudioManager mAudioManager;
        private AudioTrack mAudioTrack;
        private SwitchPreferenceCompat mTogglePref;
        private int mSavedVolume = -1;

        @Override
        public void onCreatePreferences(Bundle savedInstanceState, String rootKey) {
            setPreferencesFromResource(R.xml.clear_speaker_settings, rootKey);
            mAudioManager = (AudioManager) requireContext()
                    .getSystemService(Context.AUDIO_SERVICE);

            mTogglePref = findPreference("clear_speaker_enable");
            if (mTogglePref != null) {
                mTogglePref.setOnPreferenceChangeListener(this);
            }
        }

        @Override
        public void onPause() {
            super.onPause();
            stopCleaning();
        }

        @Override
        public void onDestroy() {
            super.onDestroy();
            stopCleaning();
        }

        @Override
        public boolean onPreferenceChange(Preference preference, Object newValue) {
            if (!"clear_speaker_enable".equals(preference.getKey())) {
                return false;
            }
            if (Boolean.TRUE.equals(newValue)) {
                return startCleaning();
            } else {
                stopCleaning();
                return true;
            }
        }

        private boolean startCleaning() {
            stopCleaning();
            if (mAudioManager != null) {
                mSavedVolume = mAudioManager.getStreamVolume(AudioManager.STREAM_MUSIC);
                final int maxVol = mAudioManager.getStreamMaxVolume(AudioManager.STREAM_MUSIC);
                mAudioManager.setStreamVolume(AudioManager.STREAM_MUSIC, maxVol, 0);
            }

            // 1 second of 165 Hz low-frequency tone, looped seamlessly for 30 seconds
            final short[] pcm = new short[SAMPLE_RATE];
            for (int i = 0; i < pcm.length; i++) {
                final double angle = 2.0 * Math.PI * TONE_HZ * i / SAMPLE_RATE;
                pcm[i] = (short) (Math.sin(angle) * Short.MAX_VALUE * 0.9);
            }

            final AudioAttributes attrs = new AudioAttributes.Builder()
                    .setUsage(AudioAttributes.USAGE_MEDIA)
                    .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                    .build();
            final AudioFormat format = new AudioFormat.Builder()
                    .setSampleRate(SAMPLE_RATE)
                    .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                    .setChannelMask(AudioFormat.CHANNEL_OUT_MONO)
                    .build();

            mAudioTrack = new AudioTrack.Builder()
                    .setAudioAttributes(attrs)
                    .setAudioFormat(format)
                    .setBufferSizeInBytes(pcm.length * 2)
                    .setTransferMode(AudioTrack.MODE_STATIC)
                    .build();

            if (mAudioTrack.getState() != AudioTrack.STATE_INITIALIZED) {
                stopCleaning();
                return false;
            }

            mAudioTrack.write(pcm, 0, pcm.length);
            mAudioTrack.setLoopPoints(0, pcm.length, -1);
            mAudioTrack.play();

            mHandler.postDelayed(mStopTask, CLEAN_DURATION_MS);
            return true;
        }

        private void stopCleaning() {
            mHandler.removeCallbacks(mStopTask);
            if (mAudioTrack != null) {
                try {
                    if (mAudioTrack.getPlayState() == AudioTrack.PLAYSTATE_PLAYING) {
                        mAudioTrack.stop();
                    }
                    mAudioTrack.release();
                } catch (IllegalStateException ignored) {
                }
                mAudioTrack = null;
            }
            if (mAudioManager != null && mSavedVolume >= 0) {
                mAudioManager.setStreamVolume(AudioManager.STREAM_MUSIC, mSavedVolume, 0);
                mSavedVolume = -1;
            }
            if (mTogglePref != null && mTogglePref.isChecked()) {
                mTogglePref.setChecked(false);
            }
        }
    }
}
