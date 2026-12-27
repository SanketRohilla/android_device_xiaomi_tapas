/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cstddef>

extern "C" {

int perf_lock_acq(int handle, int /*duration*/, int* /*list*/, int /*numArgs*/) {
    return handle > 0 ? handle : 1;
}

int perf_lock_rel(int /*handle*/) {
    return 0;
}

int perf_lock_acq_rel(int handle, int /*duration*/, int* /*list*/, int /*numArgs*/,
                      int /*reserved*/) {
    return handle > 0 ? handle : 1;
}

int perf_lock_rel_offload(int /*handle*/) {
    return 0;
}

int perf_lock_cmd(int /*cmd*/) {
    return 0;
}

int perf_lock_use_profile(int handle, int /*profile*/) {
    return handle > 0 ? handle : 1;
}

int perf_hint(int /*hint*/, const char* /*pkg*/, int /*duration*/, int /*type*/) {
    return 1;
}

int perf_hint_acq_rel(int handle, int /*hint*/, const char* /*pkg*/, int /*duration*/,
                      int /*type*/, int /*numArgs*/, int* /*list*/) {
    return handle > 0 ? handle : 1;
}

int perf_hint_acq_rel_offload(int handle, int /*hint*/, const char* /*pkg*/, int /*duration*/,
                              int /*type*/, int /*numArgs*/, int* /*list*/) {
    return handle > 0 ? handle : 1;
}

int perf_hint_offload(int /*hint*/, const char* /*pkg*/, int /*duration*/, int /*type*/,
                      int /*numArgs*/, int* /*list*/) {
    return 1;
}

int perf_hint_renew(int handle, int /*hint*/, const char* /*pkg*/, int /*duration*/,
                    int /*type*/, int /*numArgs*/, int* /*list*/) {
    return handle > 0 ? handle : 1;
}

}  // extern "C"
