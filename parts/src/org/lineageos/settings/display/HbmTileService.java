/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.display;

import org.lineageos.settings.Constants;
import org.lineageos.settings.utils.SysfsToggleTileService;

public class HbmTileService extends SysfsToggleTileService {

    @Override
    protected String getSysfsPath() {
        return Constants.DISP_PARAM_PATH;
    }

    @Override
    protected String getPrefKey() {
        return Constants.PREF_HBM;
    }

    @Override
    protected String getOnValue() {
        return Constants.DISP_HBM_ON;
    }

    @Override
    protected String getOffValue() {
        return Constants.DISP_HBM_OFF;
    }
}
