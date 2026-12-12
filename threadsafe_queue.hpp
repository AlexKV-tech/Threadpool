#pragma once

#include <condition_variable>
#include <memory>
#include <mutex>
#include <queue>
#include <utility>

template <typename T> class ThreadSafeQueue {
    std::queue<T> data_queue;
    mutable std::mutex mut;
    std::condition_variable data_cond;
    bool done;

  public:
    ThreadSafeQueue() : done(false) {}

    ThreadSafeQueue(const ThreadSafeQueue &q) {
        std::lock_guard<std::mutex> lg(q.mut);
        data_queue = q.data_queue;
        done = q.done;
    }

    ThreadSafeQueue &operator=(const ThreadSafeQueue &) = delete;

    void shutdown() {
        {
            std::lock_guard<std::mutex> lg(mut);
            done = true;
        }
        data_cond.notify_all();
    }

    void push(T new_value) {
        {
            std::lock_guard<std::mutex> lg(mut);
            if (done)
                return;
            data_queue.push(std::move(new_value));
        }
        data_cond.notify_one();
    }

    bool try_pop(T &value) {
        std::lock_guard<std::mutex> lg(mut);
        if (data_queue.empty())
            return false;
        value = std::move(data_queue.front());
        data_queue.pop();
        return true;
    }

    std::shared_ptr<T> try_pop() {
        std::lock_guard<std::mutex> lg(mut);
        if (data_queue.empty())
            return std::shared_ptr<T>();
        auto top_val_ptr = std::make_shared<T>(std::move(data_queue.front()));
        data_queue.pop();
        return top_val_ptr;
    }

    bool wait_and_pop(T &value) {
        std::unique_lock<std::mutex> lg(mut);
        data_cond.wait(lg, [this] { return !data_queue.empty() || done; });
        if (data_queue.empty())
            return false;
        value = std::move(data_queue.front());
        data_queue.pop();
        return true;
    }

    std::shared_ptr<T> wait_and_pop() {
        std::unique_lock<std::mutex> lg(mut);
        data_cond.wait(lg, [this] { return !data_queue.empty() || done; });
        if (data_queue.empty())
            return std::shared_ptr<T>();
        auto top_val_ptr = std::make_shared<T>(std::move(data_queue.front()));
        data_queue.pop();
        return top_val_ptr;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lg(mut);
        return data_queue.empty();
    }
};
