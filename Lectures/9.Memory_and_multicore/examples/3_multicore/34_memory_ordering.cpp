#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>

#include "scope_timer.hpp"

constexpr long N = 16'000'000;   // iterations per thread

struct Data
{
    std::atomic_flag flag = ATOMIC_FLAG_INIT;
    volatile long counter = 0;

    void lock(std::memory_order order)
    {
        while (flag.test_and_set(order)) {}
    }

    void unlock(std::memory_order order)
    {
        flag.clear(order);
    }

    void reset()
    {
        if (flag.test())
            throw std::logic_error("locked");
        counter = 0;
    }
};

alignas(64)  Data d1;
alignas(64)  Data d2;


template <std::memory_order ORDER>
void worker() {
    static_assert(ORDER != std::memory_order_acq_rel);
    constexpr std::memory_order UNLOCK_ORDER =
        ORDER == std::memory_order_acquire ? std::memory_order_release : ORDER;


    for (long i = 0; i < N; ++i) {
        d1.lock(ORDER);
        ++d1.counter;
        d1.unlock(UNLOCK_ORDER);

        d2.lock(ORDER);
        ++d2.counter;
        d2.unlock(UNLOCK_ORDER);
    }
}

template <std::memory_order ORDER>
void bench_mutex(const char* name) {
    d1.reset();
    d2.reset();

    {
        scope_timer _{name};
        std::jthread a(worker<ORDER>),
                    b(worker<ORDER>);
    }

    bool ok = (d1.counter == 2 * N) && (d2.counter == 2 * N);
    if (!ok)
        std::fputs("DATA RACE!", stderr);
}

int main() {
    bench_mutex<std::memory_order_relaxed>("relaxed"); // On ARM may print "DATA RACE!"
    bench_mutex<std::memory_order_acquire>("acq/rel");
    bench_mutex<std::memory_order_seq_cst>("seq_cst");
}