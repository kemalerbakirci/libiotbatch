#ifndef LIBIOTBATCH_FLUSH_POLICY_HPP
#define LIBIOTBATCH_FLUSH_POLICY_HPP

#include <chrono>
#include <mutex>
#include <cstddef>

namespace libiotbatch {

class FlushPolicy {
public:
    FlushPolicy() = default;
    
    // Copy operations
    FlushPolicy(const FlushPolicy& other) {
        std::lock_guard<std::mutex> lock(other.mutex_);
        max_items_ = other.max_items_;
        max_bytes_ = other.max_bytes_;
        max_interval_ = other.max_interval_;
    }
    
    FlushPolicy& operator=(const FlushPolicy& other) {
        if (this != &other) {
            std::lock(mutex_, other.mutex_);
            std::lock_guard<std::mutex> lock1(mutex_, std::adopt_lock);
            std::lock_guard<std::mutex> lock2(other.mutex_, std::adopt_lock);
            
            max_items_ = other.max_items_;
            max_bytes_ = other.max_bytes_;
            max_interval_ = other.max_interval_;
        }
        return *this;
    }
    
    // Configuration
    void setMaxItems(size_t max_items);
    void setMaxBytes(size_t max_bytes);
    void setMaxInterval(std::chrono::milliseconds max_interval);
    
    // Check if flush should be triggered
    bool shouldFlush(size_t item_count, 
                     size_t total_size, 
                     std::chrono::steady_clock::time_point first_add_time) const;
    
    // Getters (thread-safe)
    size_t getMaxItems() const;
    size_t getMaxBytes() const;
    std::chrono::milliseconds getMaxInterval() const;
    
    // Reset timer window
    void resetTimer();

private:
    mutable std::mutex mutex_;
    size_t max_items_ = 0;          // 0 = no limit
    size_t max_bytes_ = 0;          // 0 = no limit
    std::chrono::milliseconds max_interval_{0}; // 0 = no limit
};

} // namespace libiotbatch

#endif // LIBIOTBATCH_FLUSH_POLICY_HPP
