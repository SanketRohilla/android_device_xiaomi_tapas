/*
 * SPDX-FileCopyrightText: 2026 TeamRemixReborn
 * SPDX-License-Identifier: Apache-2.0
 */

namespace android {

class MiEvent {
  public:
    explicit MiEvent(unsigned int eventId);
    ~MiEvent();
    int report();
};

MiEvent::MiEvent(unsigned int /* eventId */) {}

MiEvent::~MiEvent() {}

int MiEvent::report() {
    return 0;
}

}  // namespace android
