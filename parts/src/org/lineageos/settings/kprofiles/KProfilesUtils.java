/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.kprofiles;

import org.lineageos.settings.Constants;
import org.lineageos.settings.utils.FileUtils;

public final class KProfilesUtils {

    private KProfilesUtils() {}

    public static String getNodePath() {
        for (String path : Constants.KPROFILES_PATHS) {
            if (FileUtils.fileExists(path)) {
                return path;
            }
        }
        return null;
    }

    public static boolean isSupported() {
        final String path = getNodePath();
        return path != null && FileUtils.isFileWritable(path);
    }

    public static String readMode() {
        final String path = getNodePath();
        if (path == null) {
            return null;
        }
        final String val = FileUtils.readOneLine(path);
        return val != null ? val.trim() : null;
    }

    public static boolean writeModeIfSupported(String mode) {
        final String path = getNodePath();
        if (path == null || !FileUtils.isFileWritable(path)) {
            return false;
        }
        return FileUtils.writeLine(path, mode);
    }
}
