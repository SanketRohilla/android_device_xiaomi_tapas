#!/vendor/bin/sh
#
# SPDX-FileCopyrightText: 2026 TeamRemixReborn
# SPDX-License-Identifier: Apache-2.0
#
# Linux 7.3.11-native post-boot tuning (EEVDF + MGLRU; no legacy 5.15 schedutil hacks).
#

# MGLRU thrash prevention window (ms)
if [ -w /sys/kernel/mm/lru_gen/min_ttl_ms ]; then
    echo 1000 > /sys/kernel/mm/lru_gen/min_ttl_ms
fi

# ZRAM safety check: configure lz4 and enable swap only if zram0 is not active yet
if ! grep -q '/dev/block/zram0' /proc/swaps 2>/dev/null; then
    if [ -w /sys/block/zram0/comp_algorithm ]; then
        echo lz4 > /sys/block/zram0/comp_algorithm 2>/dev/null || true
    fi
fi

# EEVDF uclamp tuning for foreground responsiveness & background capping
if [ -w /dev/cpuctl/top-app/cpu.uclamp.min ]; then
    echo 0 > /dev/cpuctl/top-app/cpu.uclamp.min
fi
if [ -w /dev/cpuctl/top-app/cpu.uclamp.latency_sensitive ]; then
    echo 1 > /dev/cpuctl/top-app/cpu.uclamp.latency_sensitive
fi
if [ -w /dev/cpuctl/background/cpu.uclamp.max ]; then
    echo 50 > /dev/cpuctl/background/cpu.uclamp.max
fi

# Set runtime UFS block read-ahead cleanly after boot completes
for queue in /sys/devices/platform/soc/4804000.ufshc/host*/target*/*/block/*/queue; do
    if [ -w "${queue}/read_ahead_kb" ]; then
        echo 128 > "${queue}/read_ahead_kb"
    fi
done
