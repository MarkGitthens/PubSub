#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace DriftPubSub {
class ThreadPool {
public:
  explicit ThreadPool(std::size_t count = std::thread::hardware_concurrency()) {
    if (!count)
      count = 1;

    try {
      for (std::size_t i = 0; i < count; i++) {
        workers_.emplace_back(&ThreadPool::worker_loop, this);
      }
    } catch (...) {
      stop();
      //Must join threads here to ensure that thrown exceptions
      //can me handled instead of causing a forced std::terminate on the 
      //already started workers.
      for (auto &t : workers_) {
        t.join();
      }
      throw;
    }
  }
  ~ThreadPool() {
    stop();

    for (auto &t : workers_) {
      t.join();
    }
  }

  ThreadPool(const ThreadPool &) = delete;
  ThreadPool &operator=(const ThreadPool &) = delete;
  ThreadPool(ThreadPool &&) = delete;
  ThreadPool &operator=(ThreadPool &&) = delete;

  template <class F, class... Args> auto submit(F &&f, Args &&...args) {

    using result_type = std::invoke_result_t<F, Args...>;

    auto task = std::make_shared<std::packaged_task<result_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...));

    std::future<result_type> result = task->get_future();

    {
      std::lock_guard<std::mutex> lock(mutex_);
      if (stop_)
        throw std::runtime_error("ThreadPool stopping");

      tasks_.emplace([task] {
        try {
          (*task)();
        } catch (...) {
          // exception already stored in future
        }
      });
    }

    cv_.notify_one();

    return result;
  }

private:
  void worker_loop() {
    for (;;) {
      std::function<void()> task;

      {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return stop_ || !tasks_.empty(); });

        if (stop_ && tasks_.empty())
          return;

        task = std::move(tasks_.front());
        tasks_.pop();
      }

      task();
    }
  }

  void stop() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      stop_ = true;
    }
    cv_.notify_all();
  }

  std::vector<std::thread> workers_;

  std::queue<std::function<void()>> tasks_;
  std::mutex mutex_;
  std::condition_variable cv_;

  bool stop_ = false;
};
} // namespace DriftPubSub