#include "libiotbatch/metrics.hpp"

namespace libiotbatch {

void Metrics::recordFlush(size_t batch_size) {
    total_flushed_batches_.fetch_add(1, std::memory_order_relaxed);
    total_items_flushed_.fetch_add(batch_size, std::memory_order_relaxed);
}

void Metrics::recordDrop(size_t items_dropped) {
    total_items_dropped_.fetch_add(items_dropped, std::memory_order_relaxed);
}

size_t Metrics::getTotalFlushedBatches() const {
    return total_flushed_batches_.load(std::memory_order_relaxed);
}

size_t Metrics::getTotalItemsFlushed() const {
    return total_items_flushed_.load(std::memory_order_relaxed);
}

size_t Metrics::getTotalItemsDropped() const {
    return total_items_dropped_.load(std::memory_order_relaxed);
}

double Metrics::getAverageBatchSize() const {
    size_t batches = total_flushed_batches_.load(std::memory_order_relaxed);
    size_t items = total_items_flushed_.load(std::memory_order_relaxed);
    
    if (batches == 0) {
        return 0.0;
    }
    
    return static_cast<double>(items) / static_cast<double>(batches);
}

void Metrics::reset() {
    total_flushed_batches_.store(0, std::memory_order_relaxed);
    total_items_flushed_.store(0, std::memory_order_relaxed);
    total_items_dropped_.store(0, std::memory_order_relaxed);
}

} // namespace libiotbatch
