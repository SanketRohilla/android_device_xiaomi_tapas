// SPDX-License-Identifier: Apache-2.0
// SPDX-FileCopyrightText: 2026 TeamRemixReborn

#include <C2FenceFactory.h>
#include <android/hardware/graphics/bufferqueue/1.0/IGraphicBufferProducer.h>
#include <utils/StrongPointer.h>

// Symbol exported for Android 15 libcodec2_hidl@1.0:
// _ZN15_C2FenceFactory22CreateFromNativeHandleEPK13native_handle
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wreturn-type-c-linkage"
extern "C" C2Fence _ZN15_C2FenceFactory22CreateFromNativeHandleEPK13native_handle(
        const native_handle_t* handle) {
    return _C2FenceFactory::CreateFromNativeHandle(handle, false);
}
#pragma clang diagnostic pop

namespace android {

class GraphicBufferSource {
public:
    sp<::android::hardware::graphics::bufferqueue::V1_0::IGraphicBufferProducer>
    getHGraphicBufferProducer_V1_0() const;

    sp<::android::hardware::graphics::bufferqueue::V1_0::IGraphicBufferProducer>
    getHGraphicBufferProducer() const;
};

sp<::android::hardware::graphics::bufferqueue::V1_0::IGraphicBufferProducer>
GraphicBufferSource::getHGraphicBufferProducer() const {
    return getHGraphicBufferProducer_V1_0();
}

}  // namespace android
