# Architecture Overview

This document describes the architecture and design decisions of libiotbatch.

## High-Level Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                        libiotbatch                          │
├─────────────────────────────────────────────────────────────┤
│  ┌─────────────┐    ┌──────────────┐    ┌──────────────┐   │
│  │   Batcher   │◄──►│ FlushPolicy  │    │ ThreadLoop   │   │
│  │   <T>       │    │              │    │              │   │
│  └─────────────┘    └──────────────┘    └──────────────┘   │
│         │                   │                   │          │
│         │                   │                   │          │
│         ▼                   ▼                   ▼          │
│  ┌─────────────┐    ┌──────────────┐    ┌──────────────┐   │
│  │   Buffer    │    │   Triggers   │    │   Timer      │   │
│  │ std::vector │    │  - Count     │    │   Thread     │   │
│  │    <T>      │    │  - Size      │    │              │   │
│  │             │    │  - Time      │    │              │   │
│  └─────────────┘    └──────────────┘    └──────────────┘   │
└─────────────────────────────────────────────────────────────┘
```

## Core Components

### Batcher<T>

The main template class that manages data buffering and flushing.

**Responsibilities:**
- Buffering incoming data items of type T
- Coordinating with FlushPolicy to determine when to flush
- Managing thread safety with std::mutex
- Executing user-provided flush callbacks
- Integrating with ThreadLoop for time-based flushing

**Key Design Decisions:**
- Header-only template for zero-cost abstraction
- Move semantics support for efficient data handling
- Thread-safe design using std::mutex
- RAII cleanup in destructor

### FlushPolicy

A configuration class that defines when batches should be flushed.

**Responsibilities:**
- Storing flush thresholds (count, size, time)
- Evaluating flush conditions
- Thread-safe access to configuration

**Design Patterns:**
- Value object pattern for configuration
- Thread-safe using std::mutex
- Default "no limits" behavior

### ThreadLoop

A reusable background thread utility for periodic tasks.

**Responsibilities:**
- Running periodic tasks at configurable intervals
- Clean thread lifecycle management
- Precise timing using condition_variable

**Design Features:**
- RAII thread management
- Exception safety in task execution
- Precise timing with condition_variable
- Clean shutdown mechanism

## Data Flow

```
┌─────────────────────────────────────────────────────────────┐
│                      Data Flow Diagram                      │
└─────────────────────────────────────────────────────────────┘

1. add(item) called
         │
         ▼
2. Acquire mutex lock
         │
         ▼
3. Add to buffer + update size
         │
         ▼
4. Check FlushPolicy.shouldFlush()
         │
    ┌────▼─────┐
    │ Should   │     No     ┌─────────────────┐
    │ Flush?   ├───────────►│ Release lock    │
    │          │            │ and return      │
    └────┬─────┘            └─────────────────┘
         │ Yes
         ▼
5. Call flush callback
         │
         ▼
6. Clear buffer + reset state
         │
         ▼
7. Release lock
```

## Thread Safety Model

### Synchronization Strategy

libiotbatch uses a conservative locking strategy to ensure data consistency:

- **Single Mutex**: Each Batcher instance uses one std::mutex
- **Coarse-Grained Locking**: Protects entire add() and flush() operations
- **Lock Duration**: Minimal - only during buffer modifications

### Thread Interaction Patterns

```
Thread 1 (Producer)         Thread 2 (Producer)         Timer Thread
       │                           │                          │
       │ add()                     │                          │
       │ ┌─────────────────┐       │                          │
       │ │ Acquire mutex   │       │ add()                    │
       │ │ Add to buffer   │       │ │ (blocked)              │
       │ │ Check policy    │       │ │                        │
       │ │ Release mutex   │       │ │                        │
       │ └─────────────────┘       │ │                        │
       │                           │ ▼                        │
       │                           │ ┌─────────────────┐      │
       │                           │ │ Acquire mutex   │      │
       │                           │ │ Add to buffer   │      │
       │                           │ │ Trigger flush   │      │
       │                           │ │ Execute callback│      │
       │                           │ │ Clear buffer    │      │
       │                           │ │ Release mutex   │      │
       │                           │ └─────────────────┘      │
       │                           │                          │ periodic_check()
       │                           │                          │ ┌─────────────────┐
       │                           │                          │ │ Acquire mutex   │
       │                           │                          │ │ Check policy    │
       │                           │                          │ │ (may flush)     │
       │                           │                          │ │ Release mutex   │
       │                           │                          │ └─────────────────┘
```

### Deadlock Prevention

- **Single Lock Ordering**: Only one mutex per Batcher instance
- **Lock-Free Callbacks**: Callbacks executed while holding the lock (user responsibility)
- **Exception Safety**: RAII lock guards ensure automatic cleanup

## Memory Management

### Buffer Management

```cpp
template<typename T>
class Batcher {
private:
    std::vector<T> buffer_;        // Automatic memory management
    size_t current_size_bytes_;    // Cached size calculation
    // ...
};
```

**Strategy:**
- Use std::vector for automatic memory management
- Pre-allocate buffers based on expected batch sizes
- Move semantics to minimize copying
- Clear buffers after flush to free memory

### Size Calculation

The library supports custom size functions for accurate memory tracking:

```cpp
// Default: sizeof(T)
size_function_ = [](const T& item) -> size_t {
    return sizeof(T);
};

// Custom for complex types
batcher.setSizeFunction([](const ComplexType& item) -> size_t {
    return item.calculateRealSize();
});
```

## Performance Characteristics

### Time Complexity

| Operation | Time Complexity | Notes |
|-----------|----------------|-------|
| add() | O(1) amortized | Vector push_back + policy check |
| flushNow() | O(n) | Where n = batch size |
| Policy check | O(1) | Simple comparisons |

### Space Complexity

| Component | Space Usage | Notes |
|-----------|-------------|-------|
| Buffer | O(n × sizeof(T)) | Where n = items in batch |
| Policy | O(1) | Fixed size configuration |
| ThreadLoop | O(1) | Single thread + small state |

### Scalability

**Horizontal Scaling:**
- Multiple Batcher instances can run independently
- No shared global state
- Linear scaling with number of producers

**Vertical Scaling:**
- Lock contention increases with thread count
- Consider partitioning data across multiple batchers for high contention

## Error Handling Strategy

### Exception Safety

The library provides strong exception safety guarantees:

```cpp
void Batcher<T>::add(const T& item) {
    std::lock_guard<std::mutex> lock(mutex_);  // RAII
    
    // Exception here: no state change
    if (!has_items_) {
        first_add_time_ = std::chrono::steady_clock::now();
        has_items_ = true;
    }
    
    // Exception here: partial state change, but consistent
    buffer_.push_back(item);                    // May throw
    current_size_bytes_ += calculateItemSize(item);
    
    // Exception in checkAndFlush(): consistent state maintained
    checkAndFlush();
}
```

### Callback Error Isolation

User callbacks are executed within the critical section but errors are isolated:

- Library doesn't catch callback exceptions
- User responsible for callback error handling
- Failed callbacks don't corrupt library state

## Extension Points

### Custom Flush Policies

Extend FlushPolicy for complex conditions:

```cpp
class CustomFlushPolicy : public FlushPolicy {
public:
    bool shouldFlush(size_t count, size_t size, 
                    std::chrono::steady_clock::time_point start) const override {
        // Custom logic: flush during business hours only
        auto now = std::chrono::system_clock::now();
        auto hour = getHourOfDay(now);
        
        if (hour < 9 || hour > 17) {
            return false;  // Don't flush outside business hours
        }
        
        return FlushPolicy::shouldFlush(count, size, start);
    }
};
```

### Metrics Integration

The optional Metrics class provides observability:

```cpp
class InstrumentedBatcher : public Batcher<T> {
private:
    mutable Metrics metrics_;
    
protected:
    void doFlush() override {
        auto batch_size = buffer_.size();
        Batcher<T>::doFlush();
        metrics_.recordFlush(batch_size);
    }
};
```

## Future Enhancements

### Potential Improvements

1. **Lock-Free Implementation**: Use atomic operations for better performance
2. **Priority Queues**: Support priority-based flushing
3. **Compression**: Built-in data compression before callbacks
4. **Partitioning**: Automatic data partitioning for parallel processing
5. **Persistent Buffers**: Disk-backed buffers for crash recovery

### Backward Compatibility

The library is designed with backward compatibility in mind:

- New features added via optional parameters
- Existing APIs remain stable
- Template specializations for optimization
- Deprecation warnings for removed features
