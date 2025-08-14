#include "libiotbatch/thread_loop.hpp"

namespace libiotbatch {

ThreadLoop::ThreadLoop(std::chrono::milliseconds interval) 
    : interval_(interval) {
}

ThreadLoop::~ThreadLoop() {
    stop();
}

void ThreadLoop::start(Task task) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (running_.load()) {
        return; // Already running
    }
    
    task_ = std::move(task);
    stop_requested_.store(false);
    running_.store(true);
    
    thread_ = std::thread(&ThreadLoop::threadFunction, this);
}

void ThreadLoop::stop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!running_.load()) {
            return; // Not running
        }
        
        stop_requested_.store(true);
    }
    
    cv_.notify_all();
    
    if (thread_.joinable()) {
        thread_.join();
    }
    
    running_.store(false);
}

bool ThreadLoop::isRunning() const {
    return running_.load();
}

void ThreadLoop::setInterval(std::chrono::milliseconds interval) {
    std::lock_guard<std::mutex> lock(mutex_);
    interval_ = interval;
}

std::chrono::milliseconds ThreadLoop::getInterval() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return interval_;
}

void ThreadLoop::threadFunction() {
    std::unique_lock<std::mutex> lock(mutex_);
    
    while (!stop_requested_.load()) {
        // Wait for interval or stop signal
        if (cv_.wait_for(lock, interval_, [this] { return stop_requested_.load(); })) {
            break; // Stop requested
        }
        
        // Execute task if we have one
        if (task_ && !stop_requested_.load()) {
            // Unlock during task execution to avoid blocking other operations
            lock.unlock();
            try {
                task_();
            } catch (...) {
                // Ignore task exceptions to keep thread alive
            }
            lock.lock();
        }
    }
}

} // namespace libiotbatch
