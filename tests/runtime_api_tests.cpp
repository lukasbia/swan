#include "e/runtime.h"

#include <cassert>
#include <cstdint>
#include <cstring>

namespace {
int destroyed = 0;
void destroy(void*) { ++destroyed; }
void retain(void* value) { __e_retain(value); }
void release(void* value) { __e_release(value); }
}

int main() {
    const auto firstClockReading = __e_monotonic_time_ns();
    const auto secondClockReading = __e_monotonic_time_ns();
    assert(secondClockReading >= firstClockReading);

    // Enum payload ownership must retain managed values and release them once.
    void* owned = __e_allocate(8, destroy);
    assert(owned);
    const std::uint64_t payload[] = {
        static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(owned))
    };
    const std::uint8_t managed[] = {1};
    void* value = __e_enum_new(7, 1, payload, managed);
    assert(value);
    assert(__e_enum_tag(value) == 7);
    assert(__e_enum_equal(value, value) == 1);
    __e_release(owned);
    assert(destroyed == 0);
    __e_release(value);
    assert(destroyed == 1);
    assert(__e_enum_new(UINT64_MAX, 0, nullptr, nullptr) == nullptr);
    assert(__e_enum_new(0, 1, nullptr, managed) == nullptr);

    // Arrays retain values on insertion and retrieval and release stored values.
    void* array = __e_array_new(2, sizeof(void*), retain, release);
    assert(array);
    void* item = __e_allocate(4, destroy);
    assert(item);
    __e_array_set(array, 0, &item);
    assert(__e_array_length(array) == 2);
    void* copied = nullptr;
    __e_array_get(array, 0, &copied);
    assert(copied == item);
    __e_release(copied);
    __e_release(item);
    assert(destroyed == 1);
    void* iterator = __e_iterator_begin(array);
    assert(iterator && __e_iterator_has_next(iterator));
    copied = nullptr;
    __e_iterator_next(iterator, &copied);
    assert(copied != nullptr);
    __e_release(copied);
    __e_release(iterator);
    __e_release(array);
    assert(destroyed == 2);

    // Primitive arrays use one contiguous managed allocation. Their element
    // addresses remain naturally aligned and destruction must not free the
    // interior data pointer separately.
    void* numbers = __e_array_new(4, sizeof(std::int64_t), nullptr, nullptr);
    assert(numbers);
    for (std::uint64_t index = 0; index < 4; ++index) {
        auto* element = static_cast<std::int64_t*>(
            __e_array_element_ptr(numbers, index)
        );
        *element = static_cast<std::int64_t>(index * 11);
    }
    for (std::uint64_t index = 0; index < 4; ++index) {
        const auto* element = static_cast<const std::int64_t*>(
            __e_array_element_ptr(numbers, index)
        );
        assert(*element == static_cast<std::int64_t>(index * 11));
    }
    __e_release(numbers);

    // Task result ownership is balanced across creation, retrieval and release.
    void* taskValue = __e_allocate(4, destroy);
    assert(taskValue);
    void* result = taskValue;
    void* task = __e_task_new(&result, sizeof(result), retain, release);
    assert(task);
    __e_release(taskValue);
    void* taskResult = nullptr;
    __e_task_get(task, &taskResult, sizeof(taskResult));
    assert(taskResult != nullptr);
    __e_release(taskResult);
    __e_release(task);
    assert(destroyed == 3);

    char* joined = __e_string_concat("e", " runtime");
    assert(joined && std::strcmp(joined, "e runtime") == 0);
    assert(__e_string_length(joined) == 12);
    assert(__e_string_compare(joined, "e runtime") == 0);
    __e_release(joined);
    assert(__e_string_compare(nullptr, "") == 0);
    assert(__e_string_length(nullptr) == 0);

    SwanMemoryStats stats{};
    __e_memory_stats(&stats);
    assert(stats.live_objects == 0);
    assert(stats.live_bytes == 0);
    return 0;
}
