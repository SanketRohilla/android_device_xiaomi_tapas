/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.charge;

import org.lineageos.settings.Constants;
import org.lineageos.settings.utils.SysfsToggleTileService;

public class BypassChargeTileService extends SysfsToggleTileService {

    @Override
    protected String getSysfsPath() {
        return Constants.INPUT_SUSPEND_PATH;
    }

    @Override
    protected String getPrefKey() {
        return Constants.PREF_BYPASS_CHARGING;
    }

    @Override
    protected String getOnValue() {
        return "1";
    }

    @Override
    protected String getOffValue() {
        return "0";
    }
}
