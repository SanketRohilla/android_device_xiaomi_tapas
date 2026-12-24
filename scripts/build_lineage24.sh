#!/usr/bin/env bash
#
# SPDX-FileCopyrightText: 2026 TeamRemixReborn
# SPDX-License-Identifier: Apache-2.0
#

set -euo pipefail

MODE=""
ROM_DIR="${PWD}"
JOBS="$(nproc)"
CCACHE_DIR="${CCACHE_DIR:-${HOME}/.ccache}"
CCACHE_SIZE="${CCACHE_SIZE:-50G}"
LOG_FILE="build_error.log"

usage() {
    cat <<'EOF'
Usage: build_lineage24.sh [OPTIONS]

Modes (pick one):
  --sync-only       Run shallow repo sync only
  --validate-only   Run breakfast tapas + fast Soong/VINTF/SEPolicy pre-check
  --full            Run breakfast tapas + full m bacon build (default)

Options:
  --rom-dir DIR     Path to LineageOS 24.0 root directory (default: PWD)
  --jobs N          Parallel job count (default: nproc)
  --ccache-dir DIR  ccache directory (default: ~/.ccache)
  --ccache-size SZ  ccache max size (default: 50G)
  -h, --help        Show this help message
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --sync-only)
            MODE="sync"
            shift
            ;;
        --validate-only)
            MODE="validate"
            shift
            ;;
        --full)
            MODE="full"
            shift
            ;;
        --rom-dir)
            ROM_DIR="$2"
            shift 2
            ;;
        --jobs)
            JOBS="$2"
            shift 2
            ;;
        --ccache-dir)
            CCACHE_DIR="$2"
            shift 2
            ;;
        --ccache-size)
            CCACHE_SIZE="$2"
            shift 2
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "Unknown option: $1" >&2
            usage >&2
            exit 1
            ;;
    esac
done

MODE="${MODE:-full}"
cd "${ROM_DIR}"

if [[ ! -d ".repo" ]]; then
    echo "Error: ${ROM_DIR} does not contain a initialized .repo workspace." >&2
    echo "Hint: run 'repo init -u https://github.com/LineageOS/android.git -b lineage-24.0 --git-lfs --depth=1' first." >&2
    exit 1
fi

setup_ccache() {
    if command -v ccache >/dev/null 2>&1; then
        export USE_CCACHE=1
        export CCACHE_EXEC="$(command -v ccache)"
        export CCACHE_DIR
        mkdir -p "${CCACHE_DIR}"
        ccache -M "${CCACHE_SIZE}" >/dev/null
        echo "[ccache] enabled at ${CCACHE_DIR} (max ${CCACHE_SIZE})"
    else
        echo "[ccache] ccache binary not found, continuing without ccache"
    fi
}

run_sync() {
    echo "[sync] syncing lineage-24.0 + local_manifests/tapas.xml (-j${JOBS})..."
    repo sync -c -j"${JOBS}" --force-sync --no-clone-bundle --no-tags --optimized-fetch
}

run_env() {
    set +u
    # shellcheck disable=SC1091
    source build/envsetup.sh
    breakfast tapas
    set -u
}

case "${MODE}" in
    sync)
        run_sync
        ;;
    validate)
        setup_ccache
        run_env
        echo "[validate] running Soong + VINTF + SEPolicy fast pre-check..."
        m -j"${JOBS}" nothing check-vintf-all selinux_policy 2>&1 | tee "${LOG_FILE}"
        ;;
    full)
        setup_ccache
        run_env
        echo "[build] running full m bacon (-j${JOBS})..."
        m -j"${JOBS}" bacon 2>&1 | tee "${LOG_FILE}"
        ;;
esac
