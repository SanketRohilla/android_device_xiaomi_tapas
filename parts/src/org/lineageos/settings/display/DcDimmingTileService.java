/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.display;

import org.lineageos.settings.Constants;
import org.lineageos.settings.utils.SysfsToggleTileService;

public class DcDimmingTileService extends SysfsToggleTileService {

    @Override
    protected String getSysfsPath() {
        return Constants.DISP_PARAM_PATH;
    }

    @Override
    protected String getPrefKey() {
        return Constants.PREF_DC_DIMMING;
    }

    @Override
    protected String getOnValue() {
        return Constants.DISP_DC_ON;
    }

    @Override
    protected String getOffValue() {
        return Constants.DISP_DC_OFF;
    }
}
