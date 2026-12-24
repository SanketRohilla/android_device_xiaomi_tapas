/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "XiaomiTouchJNI"

#include <errno.h>
#include <fcntl.h>
#include <jni.h>
#include <log/log.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace {

constexpr const char* kTouchDevicePath = "/dev/xiaomi-touch";
constexpr unsigned int kTouchIocMagic = 'T';
constexpr int kValueTypeSize = 6;

enum ModeCmd : int {
    SET_CUR_VALUE = 0,
    GET_CUR_VALUE = 1,
    GET_DEF_VALUE = 2,
    GET_MIN_VALUE = 3,
    GET_MAX_VALUE = 4,
    GET_MODE_VALUE = 5,
    RESET_MODE = 6,
};

struct touch_ioctl_payload {
    int buf[kValueTypeSize];
};

int runTouchIoctl(int cmdNr, int mode, int value) {
    int fd = open(kTouchDevicePath, O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        ALOGW("Failed to open %s: %s", kTouchDevicePath, strerror(errno));
        return -errno;
    }

    struct touch_ioctl_payload payload {};
    payload.buf[0] = 0;  // primary touch device id
    payload.buf[1] = mode;
    payload.buf[2] = value;

    const unsigned long req = _IOWR(kTouchIocMagic, cmdNr, struct touch_ioctl_payload);
    int rc = ioctl(fd, req, &payload);
    if (rc < 0) {
        rc = -errno;
        ALOGW("ioctl(cmd=%d, mode=%d, val=%d) failed: %s", cmdNr, mode, value, strerror(errno));
    } else {
        rc = payload.buf[0];
    }

    close(fd);
    return rc;
}

}  // namespace

extern "C" {

JNIEXPORT jint JNICALL
Java_org_lineageos_settings_touch_XiaomiTouchNative_nativeSetModeValue(
        JNIEnv* /* env */, jclass /* clazz */, jint mode, jint value) {
    return runTouchIoctl(SET_CUR_VALUE, static_cast<int>(mode), static_cast<int>(value));
}

JNIEXPORT jint JNICALL
Java_org_lineageos_settings_touch_XiaomiTouchNative_nativeGetModeValue(
        JNIEnv* /* env */, jclass /* clazz */, jint mode, jint cmd) {
    return runTouchIoctl(static_cast<int>(cmd), static_cast<int>(mode), 0);
}

JNIEXPORT jint JNICALL
Java_org_lineageos_settings_touch_XiaomiTouchNative_nativeResetMode(
        JNIEnv* /* env */, jclass /* clazz */, jint mode) {
    return runTouchIoctl(RESET_MODE, static_cast<int>(mode), 0);
}

}  // extern "C"
