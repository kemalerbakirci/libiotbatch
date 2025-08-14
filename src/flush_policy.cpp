#include "libiotbatch/flush_policy.hpp"

namespace libiotbatch {

void FlushPolicy::setMaxItems(size_t max_items) {
    std::lock_guard<std::mutex> lock(mutex_);
    max_items_ = max_items;
}

void FlushPolicy::setMaxBytes(size_t max_bytes) {
    std::lock_guard<std::mutex> lock(mutex_);
    max_bytes_ = max_bytes;
}

void FlushPolicy::setMaxInterval(std::chrono::milliseconds max_interval) {
    std::lock_guard<std::mutex> lock(mutex_);
    max_interval_ = max_interval;
}

bool FlushPolicy::shouldFlush(size_t item_count, 
                              size_t total_size, 
                              std::chrono::steady_clock::time_point first_add_time) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Check item count limit
    if (max_items_ > 0 && item_count >= max_items_) {
        return true;
    }
    
    // Check byte size limit
    if (max_bytes_ > 0 && total_size >= max_bytes_) {
        return true;
    }
    
    // Check time limit
    if (max_interval_.count() > 0) {
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - first_add_time);
        if (elapsed >= max_interval_) {
            return true;
        }
    }
    
    return false;
}

size_t FlushPolicy::getMaxItems() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return max_items_;
}

size_t FlushPolicy::getMaxBytes() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return max_bytes_;
}

std::chrono::milliseconds FlushPolicy::getMaxInterval() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return max_interval_;
}

void FlushPolicy::resetTimer() {
    // Timer reset is handled by the caller (Batcher) when items are added
    // This method is kept for future extensibility
}

} // namespace libiotbatch
