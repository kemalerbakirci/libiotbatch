#ifndef LIBIOTBATCH_BATCHER_HPP
#define LIBIOTBATCH_BATCHER_HPP

#include "flush_policy.hpp"
#include "thread_loop.hpp"
#include <vector>
#include <mutex>
#include <functional>
#include <chrono>
#include <memory>

namespace libiotbatch {

template<typename T>
class Batcher {
public:
    using FlushCallback = std::function<void(const std::vector<T>&)>;
    using SizeFunction = std::function<size_t(const T&)>;
    
    explicit Batcher(const FlushPolicy& policy = FlushPolicy{});
    ~Batcher();
    
    // Non-copyable, movable
    Batcher(const Batcher&) = delete;
    Batcher& operator=(const Batcher&) = delete;
    Batcher(Batcher&&) = default;
    Batcher& operator=(Batcher&&) = default;
    
    // Configuration
    void setFlushCallback(FlushCallback callback);
    void setSizeFunction(SizeFunction size_func);
    void setFlushPolicy(const FlushPolicy& policy);
    
    // Data operations
    void add(const T& item);
    void add(T&& item);
    void flushNow();
    
    // Status
    size_t getBufferedCount() const;
    size_t getCurrentSizeBytes() const;
    bool hasFlushCallback() const;
    
    // Control
    void start();
    void stop();
    bool isRunning() const;

private:
    void checkAndFlush();
    void doFlush();
    size_t calculateItemSize(const T& item) const;
    
    mutable std::mutex mutex_;
    std::vector<T> buffer_;
    size_t current_size_bytes_ = 0;
    std::chrono::steady_clock::time_point first_add_time_;
    bool has_items_ = false;
    
    FlushCallback flush_callback_;
    SizeFunction size_function_;
    FlushPolicy flush_policy_;
    
    std::unique_ptr<ThreadLoop> timer_thread_;
    bool auto_flush_enabled_ = false;
};

// Template implementation
template<typename T>
Batcher<T>::Batcher(const FlushPolicy& policy) 
    : flush_policy_(policy) {
    // Default size function for basic types
    size_function_ = [](const T& item) -> size_t {
        return sizeof(T);
    };
}

template<typename T>
Batcher<T>::~Batcher() {
    stop();
    if (flush_callback_ && !buffer_.empty()) {
        flushNow();
    }
}

template<typename T>
void Batcher<T>::setFlushCallback(FlushCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    flush_callback_ = std::move(callback);
}

template<typename T>
void Batcher<T>::setSizeFunction(SizeFunction size_func) {
    std::lock_guard<std::mutex> lock(mutex_);
    size_function_ = std::move(size_func);
}

template<typename T>
void Batcher<T>::setFlushPolicy(const FlushPolicy& policy) {
    std::lock_guard<std::mutex> lock(mutex_);
    flush_policy_ = policy;
}

template<typename T>
void Batcher<T>::add(const T& item) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (!has_items_) {
        first_add_time_ = std::chrono::steady_clock::now();
        has_items_ = true;
    }
    
    buffer_.push_back(item);
    current_size_bytes_ += calculateItemSize(item);
    
    checkAndFlush();
}

template<typename T>
void Batcher<T>::add(T&& item) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (!has_items_) {
        first_add_time_ = std::chrono::steady_clock::now();
        has_items_ = true;
    }
    
    current_size_bytes_ += calculateItemSize(item);
    buffer_.push_back(std::move(item));
    
    checkAndFlush();
}

template<typename T>
void Batcher<T>::flushNow() {
    std::lock_guard<std::mutex> lock(mutex_);
    doFlush();
}

template<typename T>
size_t Batcher<T>::getBufferedCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return buffer_.size();
}

template<typename T>
size_t Batcher<T>::getCurrentSizeBytes() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return current_size_bytes_;
}

template<typename T>
bool Batcher<T>::hasFlushCallback() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<bool>(flush_callback_);
}

template<typename T>
void Batcher<T>::start() {
    if (flush_policy_.getMaxInterval().count() > 0) {
        timer_thread_ = std::make_unique<ThreadLoop>(flush_policy_.getMaxInterval());
        timer_thread_->start([this]() {
            std::lock_guard<std::mutex> lock(mutex_);
            if (has_items_ && flush_policy_.shouldFlush(buffer_.size(), current_size_bytes_, first_add_time_)) {
                doFlush();
            }
        });
        auto_flush_enabled_ = true;
    }
}

template<typename T>
void Batcher<T>::stop() {
    if (timer_thread_) {
        timer_thread_->stop();
        timer_thread_.reset();
        auto_flush_enabled_ = false;
    }
}

template<typename T>
bool Batcher<T>::isRunning() const {
    return timer_thread_ && timer_thread_->isRunning();
}

template<typename T>
void Batcher<T>::checkAndFlush() {
    if (has_items_ && flush_policy_.shouldFlush(buffer_.size(), current_size_bytes_, first_add_time_)) {
        doFlush();
    }
}

template<typename T>
void Batcher<T>::doFlush() {
    if (!buffer_.empty() && flush_callback_) {
        flush_callback_(buffer_);
        buffer_.clear();
        current_size_bytes_ = 0;
        has_items_ = false;
    }
}

template<typename T>
size_t Batcher<T>::calculateItemSize(const T& item) const {
    return size_function_ ? size_function_(item) : sizeof(T);
}

} // namespace libiotbatch

#endif // LIBIOTBATCH_BATCHER_HPP
