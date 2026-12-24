/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.utils;

import android.content.Context;
import android.content.SharedPreferences;
import android.util.Log;

import androidx.preference.PreferenceManager;

import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.File;
import java.io.FileReader;
import java.io.FileWriter;
import java.io.IOException;

public final class FileUtils {

    private static final String TAG = "XiaomiPartsFileUtils";

    private FileUtils() {}

    public static Context getDeContext(Context context) {
        return context.isDeviceProtectedStorage()
                ? context
                : context.createDeviceProtectedStorageContext();
    }

    public static SharedPreferences getDefaultPrefs(Context context) {
        return PreferenceManager.getDefaultSharedPreferences(getDeContext(context));
    }

    public static SharedPreferences getNamedPrefs(Context context, String name) {
        return getDeContext(context).getSharedPreferences(name, Context.MODE_PRIVATE);
    }

    public static boolean fileExists(String path) {
        return new File(path).exists();
    }

    public static boolean isFileWritable(String path) {
        File file = new File(path);
        return file.exists() && file.canWrite();
    }

    public static String readOneLine(String path) {
        try (BufferedReader reader = new BufferedReader(new FileReader(path), 512)) {
            return reader.readLine();
        } catch (IOException e) {
            Log.e(TAG, "Failed to read file: " + path, e);
            return null;
        }
    }

    public static boolean writeLine(String path, String value) {
        try (BufferedWriter writer = new BufferedWriter(new FileWriter(path))) {
            writer.write(value);
            writer.flush();
            return true;
        } catch (IOException e) {
            Log.e(TAG, "Failed to write \"" + value + "\" to " + path, e);
            return false;
        }
    }
}
