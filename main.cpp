#include "threadpool.hpp"
#include <chrono>
#include <iostream>
#include <syncstream>
#include <cmath>


void heavy_work() {
    double d = 0;
    for (int i = 0; i < 1'000'000; ++i) {
        d += std::sin(i) * std::cos(i);
    }
    volatile double prevent_optimization = d;
}

void run_parallel(int iterations) {

    ThreadPool pool(std::thread::hardware_concurrency());

    for (int i = 0; i < iterations; ++i) {
        pool.send_task([] {
            heavy_work();
        });
    }
}
void run_seq(int iterations) {
    for (int i = 0; i < iterations; ++i) {
        heavy_work();
    }
}

int main() {
    auto start = std::chrono::system_clock::now();
    run_parallel(100);
    auto end = std::chrono::system_clock::now();
    std::cout << (end - start).count() << " s\n";

    return 0;
}
// seq - 4015886448 s parallel - 855899764 s