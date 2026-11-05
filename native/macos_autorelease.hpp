// Public Objective-C runtime bridge for C++ Metal worker iterations.
#pragma once
#ifdef __APPLE__
#include <objc/message.h>
#include <objc/runtime.h>

namespace ps2::host {
class AutoreleasePool {
public:
    AutoreleasePool() {
        static const Class type = objc_getClass("NSAutoreleasePool");
        static const SEL create = sel_registerName("new");
        pool_ = reinterpret_cast<id (*)(id, SEL)>(objc_msgSend)(reinterpret_cast<id>(type), create);
    }
    ~AutoreleasePool() {
        static const SEL drain = sel_registerName("drain");
        reinterpret_cast<void (*)(id, SEL)>(objc_msgSend)(pool_, drain);
    }
    AutoreleasePool(const AutoreleasePool &) = delete;
    AutoreleasePool &operator=(const AutoreleasePool &) = delete;

private:
    id pool_;
};
} // namespace ps2::host
#endif
