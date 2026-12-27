#include <android/binder_auto_utils.h>
#include <android/binder_interface_utils.h>
#include <cstdint>
#include <memory>
#include <string>

namespace aidl::vendor::qti::diaghal {

class IIdiag : public ::ndk::ICInterface {
  public:
    static const char* descriptor;
    static std::shared_ptr<IIdiag> fromBinder(const ::ndk::SpAIBinder& binder);
};

const char* IIdiag::descriptor = "vendor.qti.diaghal.IIdiag";

std::shared_ptr<IIdiag> IIdiag::fromBinder(const ::ndk::SpAIBinder& /*binder*/) {
    return nullptr;
}

class Idiagcallback : public ::ndk::ICInterface {
  public:
    ~Idiagcallback() override = default;
};

class BnIdiagcallback : public ::ndk::BnCInterface<Idiagcallback> {
  public:
    BnIdiagcallback();
    ~BnIdiagcallback() override;
    ::ndk::SpAIBinder createBinder() override;
    ::ndk::ScopedAStatus getInterfaceVersion(int32_t* _aidl_return);
    ::ndk::ScopedAStatus getInterfaceHash(std::string* _aidl_return);
};

BnIdiagcallback::BnIdiagcallback() = default;
BnIdiagcallback::~BnIdiagcallback() = default;

::ndk::SpAIBinder BnIdiagcallback::createBinder() {
    return ::ndk::SpAIBinder(nullptr);
}

::ndk::ScopedAStatus BnIdiagcallback::getInterfaceVersion(int32_t* _aidl_return) {
    if (_aidl_return != nullptr) {
        *_aidl_return = 1;
    }
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus BnIdiagcallback::getInterfaceHash(std::string* _aidl_return) {
    if (_aidl_return != nullptr) {
        _aidl_return->clear();
    }
    return ::ndk::ScopedAStatus::ok();
}

}  // namespace aidl::vendor::qti::diaghal
