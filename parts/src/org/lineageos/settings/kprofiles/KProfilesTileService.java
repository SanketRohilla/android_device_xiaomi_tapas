/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.kprofiles;

import android.service.quicksettings.Tile;
import android.service.quicksettings.TileService;

import org.lineageos.settings.Constants;
import org.lineageos.settings.R;
import org.lineageos.settings.utils.FileUtils;

public class KProfilesTileService extends TileService {

    @Override
    public void onStartListening() {
        super.onStartListening();
        updateTile();
    }

    @Override
    public void onClick() {
        super.onClick();
        if (!KProfilesUtils.isSupported()) {
            updateTile();
            return;
        }
        int mode = parseMode(KProfilesUtils.readMode());
        int next = (mode + 1) % 4;
        String nextStr = String.valueOf(next);
        if (KProfilesUtils.writeModeIfSupported(nextStr)) {
            FileUtils.getDefaultPrefs(this)
                    .edit()
                    .putString(Constants.PREF_KPROFILES_MODE, nextStr)
                    .apply();
        }
        updateTile();
    }

    private void updateTile() {
        final Tile tile = getQsTile();
        if (tile == null) {
            return;
        }
        if (!KProfilesUtils.isSupported()) {
            tile.setState(Tile.STATE_UNAVAILABLE);
            tile.setSubtitle(getString(R.string.kprofiles_unsupported_short));
            tile.updateTile();
            return;
        }
        final int mode = parseMode(KProfilesUtils.readMode());
        final String[] labels = getResources().getStringArray(R.array.kprofiles_entries);
        tile.setState(mode == 0 ? Tile.STATE_INACTIVE : Tile.STATE_ACTIVE);
        tile.setSubtitle(mode >= 0 && mode < labels.length ? labels[mode] : labels[0]);
        tile.updateTile();
    }

    private static int parseMode(String value) {
        try {
            int parsed = value != null ? Integer.parseInt(value.trim()) : 0;
            return (parsed >= 0 && parsed <= 3) ? parsed : 0;
        } catch (NumberFormatException e) {
            return 0;
        }
    }
}
