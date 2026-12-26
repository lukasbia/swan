#include "e/runtime.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <thread>
#include <vector>

namespace {
std::uint64_t destroyed = 0;
void destroyObject(void*) { ++destroyed; }
}

int main() {
    SwanMemoryStats before{};
    __e_memory_stats(&before);
    assert(before.live_objects == 0);

    void* object = __e_allocate(sizeof(std::size_t), destroyObject);
    assert(object && *static_cast<std::size_t*>(object) == 0);
    SwanMemoryStats allocated{};
    __e_memory_stats(&allocated);
    assert(allocated.live_objects == 1);
    assert(allocated.live_bytes >= sizeof(std::size_t));

    __e_retain(object);
    __e_release(object);
    assert(destroyed == 0);
    __e_release(object);
    assert(destroyed == 1);

    void* second = __e_allocate(16, destroyObject);
    assert(second);
    __e_destroy(second);
    assert(destroyed == 2);

    int stackValue = 0;
    __e_retain(&stackValue);
    __e_release(&stackValue);
    __e_destroy(&stackValue);
    __e_release(nullptr);
    __e_retain(nullptr);

    // Concurrent retains/releases exercise the runtime's shared lookup path.
    void* shared = __e_allocate(8, destroyObject);
    assert(shared);
    constexpr int threadCount = 8;
    constexpr int iterations = 10000;
    std::vector<std::thread> workers;
    for (int t = 0; t < threadCount; ++t) {
        __e_retain(shared);
        workers.emplace_back([shared] {
            for (int i = 0; i < iterations; ++i) {
                __e_retain(shared);
                __e_release(shared);
            }
            __e_release(shared);
        });
    }
    for (auto& worker : workers) worker.join();
    __e_release(shared);

    // Concurrent independent allocation lifetimes exercise registry sharding,
    // not only contention on one shared object's reference counter.
    workers.clear();
    constexpr int allocationsPerThread = 2500;
    for (int t = 0; t < threadCount; ++t) {
        workers.emplace_back([] {
            for (int i = 0; i < allocationsPerThread; ++i) {
                void* item = __e_allocate(
                    static_cast<std::uint64_t>((i % 64) + 1), nullptr
                );
                assert(item);
                __e_retain(item);
                __e_release(item);
                __e_release(item);
            }
        });
    }
    for (auto& worker : workers) worker.join();

    // Allocation/release churn catches leaks and runaway live-byte accounting.
    __e_memory_stats_reset_peak();
    for (int i = 0; i < 20000; ++i) {
        void* item = __e_allocate(static_cast<std::uint64_t>((i % 128) + 1), nullptr);
        assert(item);
        __e_release(item);
    }
    SwanMemoryStats after{};
    __e_memory_stats(&after);
    assert(after.live_objects == 0);
    assert(after.live_bytes == 0);
    assert(after.peak_objects >= 1);
    assert(after.peak_bytes >= 1);
    assert(after.allocation_failures == 0);
    assert(after.invalid_reference_operations >= 3);
    assert(after.reference_overflows == 0);

    // Overflow-sized allocations must fail cleanly rather than wrap.
    void* impossible = __e_allocate(std::numeric_limits<std::uint64_t>::max(), nullptr);
    assert(impossible == nullptr);
    __e_memory_stats(&after);
    assert(after.allocation_failures >= 1);
    assert(after.live_objects == 0);
    assert(after.live_bytes == 0);
    return 0;
}
