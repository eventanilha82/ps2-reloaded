// Exercise the real Objective-C lifetime boundary with synthetic objects.
#include "native/macos_autorelease.hpp"
#include <atomic>
#include <cstdio>
#include <thread>

#ifdef __APPLE__
namespace {
std::atomic<unsigned> destroyed{0};
void destroy(id object, SEL selector) {
    destroyed.fetch_add(1, std::memory_order_relaxed);
    objc_super parent{object, class_getSuperclass(object_getClass(object))};
    reinterpret_cast<void (*)(objc_super *, SEL)>(objc_msgSendSuper)(&parent, selector);
}
}
#endif

int main(int argc, char **) {
#ifdef __APPLE__
    Class type = objc_allocateClassPair(objc_getClass("NSObject"), "PS2PoolTestObject", 0);
    if (!type || !class_addMethod(type, sel_registerName("dealloc"), reinterpret_cast<IMP>(destroy), "v@:")) return 2;
    objc_registerClassPair(type);
    unsigned before_thread_exit = 0;
    std::thread worker([&] {
        const auto create = [&] {
            id object = reinterpret_cast<id (*)(id, SEL)>(objc_msgSend)(reinterpret_cast<id>(type), sel_registerName("new"));
            reinterpret_cast<id (*)(id, SEL)>(objc_msgSend)(object, sel_registerName("autorelease"));
        };
        if (argc > 1) { create(); create(); }
        else { const ps2::host::AutoreleasePool pool; create(); create(); }
        before_thread_exit = destroyed.load(std::memory_order_relaxed);
    });
    worker.join();
    if ((argc > 1 && before_thread_exit != 0) || (argc == 1 && before_thread_exit != 2)) return 1;
    std::fprintf(stderr, "[macos-pool] %s: destroyed=%u before worker exit\n", argc > 1 ? "unpooled control" : "scoped lifetime passed", before_thread_exit);
#else
    (void)argc;
    std::fprintf(stderr, "[macos-pool] not applicable on this platform\n");
#endif
}
