#ifndef LIBIOTBATCH_METRICS_HPP
#define LIBIOTBATCH_METRICS_HPP

#include <atomic>
#include <mutex>
#include <cstddef>

namespace libiotbatch {

class Metrics {
public:
    Metrics() = default;
    
    // Update metrics (called during flush)
    void recordFlush(size_t batch_size);
    void recordDrop(size_t items_dropped);
    
    // Accessors
    size_t getTotalFlushedBatches() const;
    size_t getTotalItemsFlushed() const;
    size_t getTotalItemsDropped() const;
    double getAverageBatchSize() const;
    
    // Management
    void reset();

private:
    std::atomic<size_t> total_flushed_batches_{0};
    std::atomic<size_t> total_items_flushed_{0};
    std::atomic<size_t> total_items_dropped_{0};
};

} // namespace libiotbatch

#endif // LIBIOTBATCH_METRICS_HPP
