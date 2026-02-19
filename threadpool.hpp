#pragma once

#include "threadsafe_queue.hpp"
#include <functional>
#include <thread>
#include <utility>

class ThreadPool {
    size_t num_threads;
    ThreadSafeQueue<std::function<void()>> work_queue;
    std::vector<std::thread> threads;

  public:
    explicit ThreadPool(size_t n) : num_threads(n) {
        for (size_t i = 0; i < num_threads; i++) {
            threads.emplace_back([this] { work(); });
        }
    }
    ~ThreadPool() {
        work_queue.shutdown();
        for (size_t i = 0; i < num_threads; i++) {
            threads[i].join();
        }
    }
    template <typename F> void send_task(F &&f) {
        work_queue.push(std::forward<F>(f));
    }

  private:
    void work() {
        while (true) {
            std::function<void()> task;
            if (!work_queue.wait_and_pop(task))
                break;
            task();
        }
    }
};