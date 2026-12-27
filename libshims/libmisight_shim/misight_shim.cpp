/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

#include <string>

namespace android {

class MiEvent {
  public:
    explicit MiEvent(unsigned int eventId);
    ~MiEvent();
    int report();
    MiEvent& putInt(const std::string& key, int value);
};

MiEvent::MiEvent(unsigned int /* eventId */) {}

MiEvent::~MiEvent() {}

int MiEvent::report() {
    return 0;
}

MiEvent& MiEvent::putInt(const std::string& /* key */, int /* value */) {
    return *this;
}

class MiSight {
  public:
    static int sendEvent(MiEvent& event);
};

int MiSight::sendEvent(MiEvent& /* event */) {
    return 0;
}

}  // namespace android

extern "C" {

int sendEventMisight() {
    return 0;
}

int sendEventMisightF() {
    return 0;
}

}  // extern "C"
