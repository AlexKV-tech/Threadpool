#include "threadpool.hpp"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

static void check(bool ok, const char *msg) {
    if (!ok) {
        std::cerr << "FAIL: " << msg << '\n';
        std::abort();
    }
}

double heavy_work() {
    double d = 0;
    for (int i = 0; i < 1'000'000; ++i) {
        d += std::sin(i) * std::cos(i);
    }
    volatile double prevent_opt = d;
    return prevent_opt;
}

void run_parallel(int iterations) {
    ThreadPool pool(std::thread::hardware_concurrency());
    for (int i = 0; i < iterations; ++i) {
        pool.send_task([] { heavy_work(); });
    }
}

void run_seq(int iterations) {
    for (int i = 0; i < iterations; ++i) {
        heavy_work();
    }
}

int main() {
    {
        ThreadSafeQueue<int> q1;
        q1.push(1);
        q1.push(2);

        ThreadSafeQueue<int> q2(q1);
        int v = 0;
        check(q2.try_pop(v) && v == 1, "copy pop 1");
        check(q2.try_pop(v) && v == 2, "copy pop 2");
        check(!q2.try_pop(v), "copy empty");

        q1.shutdown();
        q1.push(3);
        check(q1.wait_and_pop(v) && v == 1, "drain 1");
        check(q1.wait_and_pop(v) && v == 2, "drain 2");
        check(!q1.wait_and_pop(v), "shutdown empty");
    }

    {
        std::atomic<int> done{0};
        {
            ThreadPool pool(std::thread::hardware_concurrency());
            for (int i = 0; i < 100; ++i) {
                pool.send_task([&done] { done.fetch_add(1, std::memory_order_relaxed); });
            }
            pool.send_task([] { throw std::runtime_error("test error"); });
        }
        check(done.load() == 100, "pool tasks completed");
    }

    auto t0 = std::chrono::steady_clock::now();
    run_seq(32);
    auto t1 = std::chrono::steady_clock::now();
    run_parallel(32);
    auto t2 = std::chrono::steady_clock::now();

    auto seq_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    auto par_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1).count();
    std::cout << "seq: " << seq_ms << " ms, parallel: " << par_ms << " ms\n";
    return 0;
}
