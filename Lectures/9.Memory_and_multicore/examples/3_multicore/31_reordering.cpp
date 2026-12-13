#include <barrier>
#include <thread>
#include <atomic>
#include <chrono>
#include <iostream>

using namespace std::chrono_literals;

volatile int x;
volatile int y;
volatile int r1;
volatile int r2;


volatile bool stop_counting;
long long reorderings_count;
long long total_count;


void check_and_reset() noexcept
{
    if (stop_counting) return;
    ++total_count;
    if (r1 ==0 && r2 == 0)
        ++reorderings_count;
    x = y = r1 = r2 = 0;
}
std::barrier start_barrier{2};
std::barrier end_barrier{2, check_and_reset};

[[noreturn]]
void thread1_fn()
{
    while (true)
    {
        start_barrier.arrive_and_wait();
        x = 1;
        //std::atomic_thread_fence(std::memory_order_seq_cst);
        r1 = y;
        end_barrier.arrive_and_wait();
    }
}

[[noreturn]]
void thread2_fn()
{
    while (true)
    {
        start_barrier.arrive_and_wait();
        y = 1;
        //std::atomic_thread_fence(std::memory_order_seq_cst);
        r2 = x;
        end_barrier.arrive_and_wait();
    }
}

int main()
{
    std::thread t1{thread1_fn};
    std::thread t2{thread2_fn};
    t1.detach();
    t2.detach();

    std::this_thread::sleep_for(5s);

    stop_counting = true;
    double p = reorderings_count/(double)total_count*100;
    std::cout << "Reordering propability for last 5 seconds:\t" << p << "% ("<< reorderings_count << " of " <<total_count<< ")";
}