// ThreadPool tests: submit() places callables into the task queue, worker
// threads pull them from the front of the queue inside worker_loop(), and the
// returned std::future carries the result (or exception) back to the caller.
//
// Every wait uses a timeout so a broken pool reports FAIL instead of hanging.

#include "Common/threadpool.hpp"
#include "test_check.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace DriftPubSub;
using namespace std::chrono_literals;

namespace {

constexpr auto kWait = 5s;

template <class T> bool ready(std::future<T> &f, std::chrono::milliseconds d = kWait) {
  return f.wait_for(d) == std::future_status::ready;
}

int add(int a, int b) { return a + b; }

struct Counter {
  int value = 0;
  int bump(int by) { return value += by; }
};

} // namespace

int main() {
  // Unbuffered so PASS/FAIL lines survive an abort.
  std::setvbuf(stdout, nullptr, _IONBF, 0);

  // Abort the whole run if something deadlocks outside a timed wait
  // (e.g. a destructor that never returns).
  std::thread([] {
    std::this_thread::sleep_for(60s);
    std::fprintf(stderr, "watchdog: test run exceeded 60s, aborting\n");
    std::abort();
  }).detach();

  // --- submit() and futures ------------------------------------------------

  {
    ThreadPool pool(2);
    auto f = pool.submit([] { return 42; });
    CHECK(ready(f) && f.get() == 42, "submit lambda returns value through future");
  }
  {
    ThreadPool pool(2);
    auto f = pool.submit(add, 2, 3);
    CHECK(ready(f) && f.get() == 5, "submit free function with arguments");
  }
  {
    ThreadPool pool(2);
    auto f = pool.submit([](std::string s, int n) { return s + std::to_string(n); },
                         std::string("id-"), 7);
    CHECK(ready(f) && f.get() == "id-7", "submit lambda with mixed argument types");
  }
  {
    ThreadPool pool(2);
    Counter c;
    auto f = pool.submit(&Counter::bump, &c, 10);
    CHECK(ready(f) && f.get() == 10 && c.value == 10,
          "submit member function bound to object pointer");
  }
  {
    ThreadPool pool(2);
    std::atomic<bool> ran{false};
    auto f = pool.submit([&] { ran = true; });
    static_assert(std::is_same_v<decltype(f), std::future<void>>,
                  "void callable yields std::future<void>");
    CHECK(ready(f) && (f.get(), ran.load()), "submit void task runs and completes future");
  }
  {
    ThreadPool pool(2);
    auto f = pool.submit([]() -> int { throw std::runtime_error("boom"); });
    bool caught = false;
    if (ready(f)) {
      try {
        f.get();
      } catch (const std::runtime_error &e) {
        caught = std::string(e.what()) == "boom";
      }
    }
    CHECK(caught, "exception thrown in task is rethrown by future.get()");
  }
  {
    ThreadPool pool(1);
    auto bad = pool.submit([]() -> int { throw std::logic_error("x"); });
    auto good = pool.submit([] { return 1; });
    bool bad_threw = false;
    try {
      if (ready(bad))
        bad.get();
    } catch (const std::logic_error &) {
      bad_threw = true;
    }
    CHECK(bad_threw && ready(good) && good.get() == 1,
          "worker survives a throwing task and keeps processing the queue");
  }

  // --- task queue and worker_loop ------------------------------------------

  {
    ThreadPool pool(4);
    constexpr int N = 10000;
    std::atomic<int> count{0};
    std::vector<std::future<void>> fs;
    fs.reserve(N);
    for (int i = 0; i < N; ++i)
      fs.push_back(pool.submit([&] { count.fetch_add(1, std::memory_order_relaxed); }));
    bool all_ready = std::all_of(fs.begin(), fs.end(), [](auto &f) { return ready(f); });
    CHECK(all_ready && count == N, "every queued task executes exactly once");
  }
  {
    // One worker: tasks must come out of the queue in submission order.
    ThreadPool pool(1);
    constexpr int N = 500;
    std::mutex m;
    std::vector<int> order;
    std::vector<std::future<void>> fs;
    for (int i = 0; i < N; ++i)
      fs.push_back(pool.submit([&, i] {
        std::lock_guard lk(m);
        order.push_back(i);
      }));
    bool all_ready = std::all_of(fs.begin(), fs.end(), [](auto &f) { return ready(f); });
    bool fifo = order.size() == N && std::is_sorted(order.begin(), order.end());
    CHECK(all_ready && fifo, "single worker drains queue from the front (FIFO)");
  }
  {
    // N tasks that only finish once all N are running at the same time:
    // proves N distinct workers pull from the queue concurrently.
    constexpr std::size_t N = 4;
    ThreadPool pool(N);
    std::atomic<std::size_t> arrived{0};
    std::mutex m;
    std::set<std::thread::id> ids;
    std::vector<std::future<bool>> fs;
    for (std::size_t i = 0; i < N; ++i)
      fs.push_back(pool.submit([&] {
        {
          std::lock_guard lk(m);
          ids.insert(std::this_thread::get_id());
        }
        arrived.fetch_add(1);
        auto deadline = std::chrono::steady_clock::now() + 3s;
        while (arrived.load() < N) {
          if (std::chrono::steady_clock::now() > deadline)
            return false;
          std::this_thread::yield();
        }
        return true;
      }));
    bool all_met = std::all_of(fs.begin(), fs.end(),
                               [](auto &f) { return ready(f) && f.get(); });
    CHECK(all_met, "all workers run tasks concurrently");
    CHECK(ids.size() == N, "each concurrent task ran on a distinct worker thread");
  }
  {
    ThreadPool pool(3);
    auto caller = std::this_thread::get_id();
    auto f = pool.submit([] { return std::this_thread::get_id(); });
    CHECK(ready(f) && f.get() != caller, "tasks execute on a worker, not the caller thread");
  }
  {
    // Workers block on the condition variable when idle and must wake up for
    // work submitted later.
    ThreadPool pool(2);
    std::this_thread::sleep_for(100ms);
    auto f1 = pool.submit([] { return 1; });
    std::this_thread::sleep_for(100ms);
    auto f2 = pool.submit([] { return 2; });
    CHECK(ready(f1) && ready(f2) && f1.get() + f2.get() == 3,
          "idle workers wake for newly submitted tasks");
  }
  {
    ThreadPool pool(0);
    auto f = pool.submit([] { return 9; });
    CHECK(ready(f) && f.get() == 9, "count of 0 falls back to one worker");
  }
  {
    ThreadPool pool; // hardware_concurrency()
    auto f = pool.submit([] { return 3; });
    CHECK(ready(f) && f.get() == 3, "default-constructed pool runs tasks");
  }
  {
    // Many producers pushing into the queue at once.
    ThreadPool pool(4);
    constexpr int Producers = 8, PerProducer = 1000;
    std::atomic<int> sum{0};
    std::mutex fm;
    std::vector<std::future<void>> fs;
    std::vector<std::thread> producers;
    for (int p = 0; p < Producers; ++p)
      producers.emplace_back([&] {
        for (int i = 0; i < PerProducer; ++i) {
          auto f = pool.submit([&] { sum.fetch_add(1, std::memory_order_relaxed); });
          std::lock_guard lk(fm);
          fs.push_back(std::move(f));
        }
      });
    for (auto &t : producers)
      t.join();
    bool all_ready = std::all_of(fs.begin(), fs.end(), [](auto &f) { return ready(f); });
    CHECK(all_ready && sum == Producers * PerProducer,
          "concurrent submit from multiple threads loses no tasks");
  }
  {
    // A task may enqueue more work into the same pool.
    ThreadPool pool(2);
    std::promise<int> inner_result;
    auto inner_future = inner_result.get_future();
    auto outer = pool.submit([&] {
      pool.submit([&] { inner_result.set_value(77); });
    });
    CHECK(ready(outer) && ready(inner_future) && inner_future.get() == 77,
          "task can submit another task to the pool");
  }

  // --- shutdown --------------------------------------------------------------

  {
    // Destruction must join workers only after the queue is drained:
    // worker_loop exits on (stop_ && tasks_.empty()).
    std::atomic<int> done{0};
    constexpr int N = 200;
    {
      ThreadPool pool(2);
      for (int i = 0; i < N; ++i)
        pool.submit([&] {
          std::this_thread::sleep_for(100us);
          done.fetch_add(1);
        });
    }
    CHECK(done == N, "destructor runs all queued tasks before returning");
  }
  {
    // Constructing and destroying idle pools must not hang or crash.
    for (int i = 0; i < 50; ++i) {
      ThreadPool pool(4);
    }
    CHECK(true, "repeated construct/destroy of idle pools");
  }

  return test_result();
}
