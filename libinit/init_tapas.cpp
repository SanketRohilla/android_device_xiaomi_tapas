/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

#include <android-base/properties.h>
#include <sys/sysinfo.h>
#include <unistd.h>

#define _REALLY_INCLUDE_SYS__SYSTEM_PROPERTIES_H_
#include <sys/_system_properties.h>

#include <cstdlib>
#include <string>
#include <vector>

#include "vendor_init.h"

namespace {

const std::vector<std::string> kRoPropSources = {
        "",        "bootimage.", "odm.",    "odm_dlkm.", "product.",
        "system.", "system_dlkm.", "system_ext.", "vendor.", "vendor_dlkm.",
};

void propertyOverride(const std::string& prop, const std::string& value, bool add = true) {
    prop_info* pi = const_cast<prop_info*>(__system_property_find(prop.c_str()));
    if (pi != nullptr) {
        __system_property_update(pi, value.c_str(), value.size());
    } else if (add) {
        __system_property_add(prop.c_str(), prop.size(), value.c_str(), value.size());
    }
}

void setRoProductProp(const std::string& key, const std::string& value) {
    for (const auto& source : kRoPropSources) {
        const std::string prop = "ro.product." + source + key;
        if (source.empty()) {
            propertyOverride(prop, value, true);
        } else {
            propertyOverride(prop, value, false);
        }
    }
}

std::string resolveSkuModel(const std::string& sku, bool isTopaz) {
    if (isTopaz || sku == "m7n" || sku == "m7n_ss" || sku == "um7n") {
        return "23021RAA2Y";
    }
    if (sku == "m7in" || sku == "m7in_ss") {
        return "23021RAAEI";
    }
    if (sku == "m7l" || sku == "m7l_ss") {
        return "23028RA60L";
    }
    if (sku == "um7in" || sku == "um7in_ss") {
        return "23027RAD4I";
    }
    return "23021RAAEG";
}

void applyVariantProperties() {
    const std::string hwname = android::base::GetProperty("ro.boot.hwname", "tapas");
    const std::string sku = android::base::GetProperty("ro.boot.product.hardware.sku", "");
    const bool isTopaz = (hwname == "topaz");

    const std::string device = isTopaz ? "topaz" : "tapas";
    const std::string name = isTopaz ? "topaz_global" : "tapas_global";
    const std::string model = resolveSkuModel(sku, isTopaz);
    const std::string marketname = isTopaz ? "Redmi Note 12 NFC" : "Redmi Note 12";

    setRoProductProp("device", device);
    setRoProductProp("name", name);
    setRoProductProp("model", model);
    setRoProductProp("marketname", marketname);
    propertyOverride("ro.product.mod_device", name);
    propertyOverride("bluetooth.device.default_name", marketname);
    propertyOverride("vendor.usb.product_string", marketname);
}

void applyDalvikHeap() {
    struct sysinfo sys {};
    if (sysinfo(&sys) != 0) {
        return;
    }

    const unsigned long long totalBytes =
            static_cast<unsigned long long>(sys.totalram) * sys.mem_unit;
    std::string heapStartSize;
    std::string heapGrowthLimit;
    std::string heapSize;
    std::string heapTargetUtil;
    std::string heapMinFree;
    std::string heapMaxFree;

    if (totalBytes > 6144ULL * 1024 * 1024) {
        // 8 GiB RAM SKU
        heapStartSize = "16m";
        heapGrowthLimit = "256m";
        heapSize = "512m";
        heapTargetUtil = "0.5";
        heapMinFree = "8m";
        heapMaxFree = "32m";
    } else if (totalBytes >= 4096ULL * 1024 * 1024) {
        // 6 GiB RAM SKU
        heapStartSize = "16m";
        heapGrowthLimit = "256m";
        heapSize = "512m";
        heapTargetUtil = "0.5";
        heapMinFree = "8m";
        heapMaxFree = "32m";
    } else {
        // 4 GiB RAM SKU
        heapStartSize = "8m";
        heapGrowthLimit = "192m";
        heapSize = "512m";
        heapTargetUtil = "0.6";
        heapMinFree = "8m";
        heapMaxFree = "16m";
    }

    propertyOverride("dalvik.vm.heapstartsize", heapStartSize);
    propertyOverride("dalvik.vm.heapgrowthlimit", heapGrowthLimit);
    propertyOverride("dalvik.vm.heapsize", heapSize);
    propertyOverride("dalvik.vm.heaptargetutilization", heapTargetUtil);
    propertyOverride("dalvik.vm.heapminfree", heapMinFree);
    propertyOverride("dalvik.vm.heapmaxfree", heapMaxFree);
}

}  // namespace

void vendor_load_properties() {
    if (access("/system/bin/recovery", F_OK) != 0) {
        applyVariantProperties();
    }
    propertyOverride("ro.boot.hardware.revision",
                     android::base::GetProperty("ro.boot.hwversion", ""));
    applyDalvikHeap();
}
