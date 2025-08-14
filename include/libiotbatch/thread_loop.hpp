#ifndef LIBIOTBATCH_THREAD_LOOP_HPP
#define LIBIOTBATCH_THREAD_LOOP_HPP

#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <chrono>
#include <atomic>

namespace libiotbatch {

class ThreadLoop {
public:
    using Task = std::function<void()>;
    
    explicit ThreadLoop(std::chrono::milliseconds interval = std::chrono::milliseconds(1000));
    ~ThreadLoop();
    
    // Non-copyable, non-movable
    ThreadLoop(const ThreadLoop&) = delete;
    ThreadLoop& operator=(const ThreadLoop&) = delete;
    ThreadLoop(ThreadLoop&&) = delete;
    ThreadLoop& operator=(ThreadLoop&&) = delete;
    
    // Control
    void start(Task task);
    void stop();
    bool isRunning() const;
    
    // Configuration
    void setInterval(std::chrono::milliseconds interval);
    std::chrono::milliseconds getInterval() const;

private:
    void threadFunction();
    
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::thread thread_;
    std::atomic<bool> running_{false};
    std::atomic<bool> stop_requested_{false};
    
    Task task_;
    std::chrono::milliseconds interval_;
};

} // namespace libiotbatch

#endif // LIBIOTBATCH_THREAD_LOOP_HPP
