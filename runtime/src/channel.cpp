#include "e/runtime.h"

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <limits>
#include <mutex>
#include <new>

struct eRuntimeChannel {
    explicit eRuntimeChannel(std::size_t limit) : capacity(limit) {}
    const std::size_t capacity;
    mutable std::mutex mutex;
    std::condition_variable readable;
    std::condition_variable writable;
    std::deque<void*> messages;
    bool closed{false};
};

namespace {
struct ContextTaskGuard {
    explicit ContextTaskGuard(eRuntimeContext* value) : context(value) {
        active = !context || e_runtime_task_enter(context);
    }
    ~ContextTaskGuard() {
        if (context && active) e_runtime_task_leave(context);
    }
    eRuntimeContext* context;
    bool active{false};
};

uint64_t channelNow(eRuntimeContext* context) {
    return e_runtime_now_ns(context);
}

bool expired(eRuntimeContext* context, uint64_t start, uint64_t timeout) {
    if (!timeout) return false;
    const uint64_t now = channelNow(context);
    return now >= start && now - start >= timeout;
}

void setChannelTimeout(eRuntimeContext* context, const char* message) {
    if (context)
        e_runtime_set_error(context, SWAN_RUNTIME_ERROR_TIMEOUT, message, 0, 0);
}
}

extern "C" eRuntimeChannel* e_runtime_channel_create(uint64_t capacity) {
    if (!capacity || capacity > static_cast<uint64_t>(std::numeric_limits<std::size_t>::max()))
        return nullptr;
    return new (std::nothrow) eRuntimeChannel(static_cast<std::size_t>(capacity));
}

extern "C" void e_runtime_channel_close(eRuntimeChannel* channel) {
    if (!channel) return;
    {
        std::lock_guard<std::mutex> lock(channel->mutex);
        channel->closed = true;
    }
    channel->readable.notify_all();
    channel->writable.notify_all();
}

extern "C" void e_runtime_channel_destroy(eRuntimeChannel* channel) {
    if (!channel) return;
    e_runtime_channel_close(channel);
    delete channel;
}

extern "C" int32_t e_runtime_channel_send(eRuntimeContext* context,
    eRuntimeChannel* channel, void* message, uint64_t timeoutNs) {
    if (!channel || !message) return 0;
    ContextTaskGuard task(context);
    if (!task.active || (context && !e_runtime_check(context))) return 0;
    const uint64_t started = channelNow(context);
    std::unique_lock<std::mutex> lock(channel->mutex);
    while (!channel->closed && channel->messages.size() >= channel->capacity) {
        if (context && !e_runtime_check(context)) return 0;
        if (expired(context, started, timeoutNs)) {
            lock.unlock();
            setChannelTimeout(context, "Runtime channel send timed out");
            return 0;
        }
        channel->writable.wait_for(lock, std::chrono::milliseconds(1));
    }
    if (channel->closed || (context && !e_runtime_check(context))) return 0;
    try {
        channel->messages.push_back(message);
    } catch (...) {
        lock.unlock();
        if (context)
            e_runtime_set_error(context, SWAN_RUNTIME_ERROR_HOST,
                                   "Unable to enqueue channel message", 0, 0);
        return 0;
    }
    lock.unlock();
    channel->readable.notify_one();
    return 1;
}

extern "C" int32_t e_runtime_channel_receive(eRuntimeContext* context,
    eRuntimeChannel* channel, void** message, uint64_t timeoutNs) {
    if (!channel || !message) return 0;
    ContextTaskGuard task(context);
    if (!task.active || (context && !e_runtime_check(context))) return 0;
    const uint64_t started = channelNow(context);
    std::unique_lock<std::mutex> lock(channel->mutex);
    while (channel->messages.empty() && !channel->closed) {
        if (context && !e_runtime_check(context)) return 0;
        if (expired(context, started, timeoutNs)) {
            lock.unlock();
            setChannelTimeout(context, "Runtime channel receive timed out");
            return 0;
        }
        channel->readable.wait_for(lock, std::chrono::milliseconds(1));
    }
    if (channel->messages.empty()) return 0;
    *message = channel->messages.front();
    channel->messages.pop_front();
    lock.unlock();
    channel->writable.notify_one();
    return 1;
}

extern "C" uint64_t e_runtime_channel_size(eRuntimeChannel* channel) {
    if (!channel) return 0;
    std::lock_guard<std::mutex> lock(channel->mutex);
    return static_cast<uint64_t>(channel->messages.size());
}
