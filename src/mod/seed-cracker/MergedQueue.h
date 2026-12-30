#pragma once

#include <blockingconcurrentqueue.h>

template<typename T>
class MergedBlockingConcurrentQueue {
    moodycamel::ConcurrentQueue<T> queue_;
    moodycamel::LightweightSemaphore* wake_;

public:
    explicit MergedBlockingConcurrentQueue(moodycamel::LightweightSemaphore* wake, size_t size = 1)
        : queue_(size), wake_(wake) {}

    bool try_dequeue(T& item) {
        return queue_.try_dequeue(item);
    }

    bool enqueue(T const& item) {
        if (!queue_.enqueue(item)) return false;
        wake_->signal();
        return true;
    }

    bool enqueue(T&& item) {
        if (!queue_.enqueue(std::move(item))) return false;
        wake_->signal();
        return true;
    }

    bool try_enqueue(T const& item) {
        if (!queue_.try_enqueue(item)) return false;
        wake_->signal();
        return true;
    }

    bool try_enqueue(T&& item) {
        if (!queue_.try_enqueue(std::move(item))) return false;
        wake_->signal();
        return true;
    }
};
