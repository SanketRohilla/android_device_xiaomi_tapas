/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.utils;

import android.service.quicksettings.Tile;
import android.service.quicksettings.TileService;

/** Base Quick Settings tile backed by a writable sysfs node and a boolean preference. */
public abstract class SysfsToggleTileService extends TileService {

    protected abstract String getSysfsPath();
    protected abstract String getPrefKey();
    protected abstract String getOnValue();
    protected abstract String getOffValue();

    @Override
    public void onStartListening() {
        super.onStartListening();
        updateTile();
    }

    @Override
    public void onClick() {
        super.onClick();
        final boolean next = !FileUtils.getDefaultPrefs(this).getBoolean(getPrefKey(), false);
        if (FileUtils.writeLine(getSysfsPath(), next ? getOnValue() : getOffValue())) {
            FileUtils.getDefaultPrefs(this)
                    .edit()
                    .putBoolean(getPrefKey(), next)
                    .apply();
        }
        updateTile();
    }

    protected void updateTile() {
        final Tile tile = getQsTile();
        if (tile == null) {
            return;
        }
        if (!FileUtils.isFileWritable(getSysfsPath())) {
            tile.setState(Tile.STATE_UNAVAILABLE);
        } else {
            final boolean enabled = FileUtils.getDefaultPrefs(this)
                    .getBoolean(getPrefKey(), false);
            tile.setState(enabled ? Tile.STATE_ACTIVE : Tile.STATE_INACTIVE);
        }
        tile.updateTile();
    }
}
