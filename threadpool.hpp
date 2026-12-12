#pragma once

#include "threadsafe_queue.hpp"
#include <cstddef>
#include <exception>
#include <functional>
#include <iostream>
#include <thread>
#include <utility>
#include <vector>

class ThreadPool {
    size_t num_threads;
    ThreadSafeQueue<std::function<void()>> work_queue;
    std::vector<std::thread> threads;

  public:
    explicit ThreadPool(size_t n) : num_threads(n == 0 ? 1 : n) {
        threads.reserve(num_threads);
        try {
            for (size_t i = 0; i < num_threads; i++) {
                threads.emplace_back([this] { work(); });
            }
        } catch (...) {
            stop();
            throw;
        }
    }

    ThreadPool(const ThreadPool &) = delete;
    ThreadPool &operator=(const ThreadPool &) = delete;
    ThreadPool(ThreadPool &&) = delete;
    ThreadPool &operator=(ThreadPool &&) = delete;

    ~ThreadPool() { stop(); }

    template <typename F> void send_task(F &&f) {
        work_queue.push(std::forward<F>(f));
    }

  private:
    void stop() {
        work_queue.shutdown();
        for (size_t i = 0; i < threads.size(); i++) {
            if (threads[i].joinable())
                threads[i].join();
        }
    }

    void work() {
        while (true) {
            std::function<void()> task;
            if (!work_queue.wait_and_pop(task))
                break;
            try {
                task();
            } catch (const std::exception &e) {
                std::cerr << "Task failed: " << e.what() << '\n';
            } catch (...) {
                std::cerr << "Task failed with unknown exception\n";
            }
        }
    }
};
