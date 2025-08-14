# API Reference

Complete API documentation for libiotbatch.

## Table of Contents

- [Batcher<T>](#batchert)
- [FlushPolicy](#flushpolicy)
- [ThreadLoop](#threadloop)
- [Metrics](#metrics)
- [Examples](#examples)

## Batcher<T>

The main template class for batching data of type `T`.

### Constructor

```cpp
explicit Batcher(const FlushPolicy& policy = FlushPolicy{});
```

**Parameters:**
- `policy`: Initial flush policy configuration

**Example:**
```cpp
FlushPolicy policy;
policy.setMaxItems(100);
Batcher<std::string> batcher(policy);
```

### Configuration Methods

#### setFlushCallback

```cpp
void setFlushCallback(FlushCallback callback);
```

Sets the callback function that will be called when a batch is ready to flush.

**Parameters:**
- `callback`: Function with signature `void(const std::vector<T>&)`

**Thread Safety:** ⚠️ Not thread-safe with concurrent add() calls

**Example:**
```cpp
batcher.setFlushCallback([](const std::vector<std::string>& batch) {
    std::cout << "Processing " << batch.size() << " items\n";
    // Process batch...
});
```

#### setSizeFunction

```cpp
void setSizeFunction(SizeFunction size_func);
```

Sets a custom function to calculate the size of individual items.

**Parameters:**
- `size_func`: Function with signature `size_t(const T&)`

**Default:** Returns `sizeof(T)` for each item

**Thread Safety:** ⚠️ Not thread-safe with concurrent add() calls

**Example:**
```cpp
batcher.setSizeFunction([](const std::string& s) {
    return s.length(); // Use string length instead of sizeof
});
```

#### setFlushPolicy

```cpp
void setFlushPolicy(const FlushPolicy& policy);
```

Updates the flush policy configuration.

**Parameters:**
- `policy`: New flush policy configuration

**Thread Safety:** ⚠️ Not thread-safe with concurrent add() calls

### Data Operations

#### add (copy)

```cpp
void add(const T& item);
```

Adds an item to the batch by copying.

**Parameters:**
- `item`: Item to add to the batch

**Thread Safety:** ✅ Thread-safe

**Behavior:**
- May trigger automatic flush if policy conditions are met
- Updates internal size tracking
- Records timestamp for first item in batch

**Example:**
```cpp
std::string data = "telemetry data";
batcher.add(data); // data is copied
```

#### add (move)

```cpp
void add(T&& item);
```

Adds an item to the batch by moving.

**Parameters:**
- `item`: Item to move into the batch

**Thread Safety:** ✅ Thread-safe

**Example:**
```cpp
batcher.add(std::move(data)); // data is moved
```

#### flushNow

```cpp
void flushNow();
```

Immediately flushes the current batch, regardless of policy conditions.

**Thread Safety:** ✅ Thread-safe

**Behavior:**
- Calls flush callback with current buffer contents
- Clears the buffer after successful callback
- No-op if buffer is empty or no callback is set

### Status Methods

#### getBufferedCount

```cpp
size_t getBufferedCount() const;
```

Returns the number of items currently in the buffer.

**Returns:** Current item count

**Thread Safety:** ✅ Thread-safe

#### getCurrentSizeBytes

```cpp
size_t getCurrentSizeBytes() const;
```

Returns the total estimated size of items in the buffer.

**Returns:** Current buffer size in bytes

**Thread Safety:** ✅ Thread-safe

#### hasFlushCallback

```cpp
bool hasFlushCallback() const;
```

Checks if a flush callback has been set.

**Returns:** `true` if callback is set, `false` otherwise

**Thread Safety:** ✅ Thread-safe

### Control Methods

#### start

```cpp
void start();
```

Starts the background timer thread for time-based flushing.

**Thread Safety:** ✅ Thread-safe

**Behavior:**
- Only starts if `FlushPolicy::getMaxInterval() > 0`
- Creates and starts a `ThreadLoop` instance
- No-op if already running

#### stop

```cpp
void stop();
```

Stops the background timer thread.

**Thread Safety:** ✅ Thread-safe

**Behavior:**
- Cleanly shuts down timer thread
- No-op if not running

#### isRunning

```cpp
bool isRunning() const;
```

Checks if the background timer is running.

**Returns:** `true` if timer thread is active

**Thread Safety:** ✅ Thread-safe

## FlushPolicy

Configuration class for flush conditions.

### Constructor

```cpp
FlushPolicy() = default;
```

Creates a policy with no limits (never auto-flush).

### Configuration Methods

#### setMaxItems

```cpp
void setMaxItems(size_t max_items);
```

Sets the maximum number of items before flushing.

**Parameters:**
- `max_items`: Maximum item count (0 = no limit)

**Thread Safety:** ✅ Thread-safe

#### setMaxBytes

```cpp
void setMaxBytes(size_t max_bytes);
```

Sets the maximum total size before flushing.

**Parameters:**
- `max_bytes`: Maximum size in bytes (0 = no limit)

**Thread Safety:** ✅ Thread-safe

#### setMaxInterval

```cpp
void setMaxInterval(std::chrono::milliseconds max_interval);
```

Sets the maximum time to wait before flushing.

**Parameters:**
- `max_interval`: Maximum wait time (0 = no limit)

**Thread Safety:** ✅ Thread-safe

### Query Methods

#### shouldFlush

```cpp
bool shouldFlush(size_t item_count, 
                 size_t total_size, 
                 std::chrono::steady_clock::time_point first_add_time) const;
```

Evaluates whether a flush should be triggered.

**Parameters:**
- `item_count`: Current number of items
- `total_size`: Current total size in bytes
- `first_add_time`: Timestamp of first item in batch

**Returns:** `true` if any limit is exceeded

**Thread Safety:** ✅ Thread-safe

#### Getters

```cpp
size_t getMaxItems() const;
size_t getMaxBytes() const;
std::chrono::milliseconds getMaxInterval() const;
```

**Thread Safety:** ✅ All getters are thread-safe

## ThreadLoop

Utility class for running periodic background tasks.

### Constructor

```cpp
explicit ThreadLoop(std::chrono::milliseconds interval = std::chrono::milliseconds(1000));
```

**Parameters:**
- `interval`: Task execution interval (default: 1000ms)

### Control Methods

#### start

```cpp
void start(Task task);
```

Starts the background thread with the given task.

**Parameters:**
- `task`: Function with signature `void()` to execute periodically

**Thread Safety:** ✅ Thread-safe

**Behavior:**
- No-op if already running
- Task exceptions are caught and ignored

#### stop

```cpp
void stop();
```

Stops the background thread.

**Thread Safety:** ✅ Thread-safe

**Behavior:**
- Blocks until thread finishes current task
- No-op if not running

#### isRunning

```cpp
bool isRunning() const;
```

**Returns:** `true` if thread is active

**Thread Safety:** ✅ Thread-safe

### Configuration Methods

#### setInterval

```cpp
void setInterval(std::chrono::milliseconds interval);
```

Updates the execution interval.

**Parameters:**
- `interval`: New interval duration

**Thread Safety:** ✅ Thread-safe

**Note:** Takes effect on next task execution

#### getInterval

```cpp
std::chrono::milliseconds getInterval() const;
```

**Returns:** Current execution interval

**Thread Safety:** ✅ Thread-safe

## Metrics

Optional class for collecting batcher statistics.

### Recording Methods

#### recordFlush

```cpp
void recordFlush(size_t batch_size);
```

Records a successful flush operation.

**Parameters:**
- `batch_size`: Number of items in the flushed batch

**Thread Safety:** ✅ Thread-safe (lock-free)

#### recordDrop

```cpp
void recordDrop(size_t items_dropped);
```

Records dropped items (user-defined criteria).

**Parameters:**
- `items_dropped`: Number of dropped items

**Thread Safety:** ✅ Thread-safe (lock-free)

### Query Methods

#### getTotalFlushedBatches

```cpp
size_t getTotalFlushedBatches() const;
```

**Returns:** Total number of flush operations

**Thread Safety:** ✅ Thread-safe

#### getTotalItemsFlushed

```cpp
size_t getTotalItemsFlushed() const;
```

**Returns:** Total number of items flushed

**Thread Safety:** ✅ Thread-safe

#### getTotalItemsDropped

```cpp
size_t getTotalItemsDropped() const;
```

**Returns:** Total number of items dropped

**Thread Safety:** ✅ Thread-safe

#### getAverageBatchSize

```cpp
double getAverageBatchSize() const;
```

**Returns:** Average items per batch (0.0 if no batches)

**Thread Safety:** ✅ Thread-safe

### Management Methods

#### reset

```cpp
void reset();
```

Resets all counters to zero.

**Thread Safety:** ✅ Thread-safe

## Examples

### Basic Usage

```cpp
#include "libiotbatch/batcher.hpp"

// Configure policy
FlushPolicy policy;
policy.setMaxItems(100);
policy.setMaxInterval(std::chrono::seconds(30));

// Create batcher
Batcher<std::string> batcher(policy);

// Set callback
batcher.setFlushCallback([](const std::vector<std::string>& batch) {
    std::cout << "Flushing " << batch.size() << " items\n";
});

// Start timer
batcher.start();

// Add data
batcher.add("item1");
batcher.add("item2");

// Manual flush
batcher.flushNow();

// Cleanup
batcher.stop();
```

### Custom Size Function

```cpp
struct CustomData {
    std::string name;
    std::vector<int> values;
};

Batcher<CustomData> batcher;

batcher.setSizeFunction([](const CustomData& data) -> size_t {
    return sizeof(CustomData) + 
           data.name.capacity() + 
           data.values.capacity() * sizeof(int);
});
```

### Error Handling in Callbacks

```cpp
batcher.setFlushCallback([](const std::vector<MyData>& batch) {
    try {
        sendToServer(batch);
    } catch (const NetworkError& e) {
        std::cerr << "Network error: " << e.what() << std::endl;
        // Implement retry logic or save to local storage
        saveToLocal(batch);
    } catch (...) {
        std::cerr << "Unknown error during flush" << std::endl;
    }
});
```

### Thread Safety Example

```cpp
Batcher<int> batcher;
batcher.setFlushCallback([](const std::vector<int>& batch) {
    // This callback may be called from multiple threads
    // Ensure thread safety in your callback implementation
    processInThreadSafeWay(batch);
});

// Multiple threads can safely call add()
std::thread t1([&]() { for(int i=0; i<1000; ++i) batcher.add(i); });
std::thread t2([&]() { for(int i=1000; i<2000; ++i) batcher.add(i); });

t1.join();
t2.join();
```

## Thread Safety Summary

| Method | Thread Safety | Notes |
|--------|---------------|--------|
| `add()` | ✅ Safe | Fully thread-safe |
| `flushNow()` | ✅ Safe | Fully thread-safe |
| `getBufferedCount()` | ✅ Safe | Atomic read |
| `getCurrentSizeBytes()` | ✅ Safe | Atomic read |
| `hasFlushCallback()` | ✅ Safe | Atomic read |
| `start()` | ✅ Safe | Idempotent |
| `stop()` | ✅ Safe | Idempotent |
| `isRunning()` | ✅ Safe | Atomic read |
| `setFlushCallback()` | ⚠️ Use with care | Not safe with concurrent `add()` |
| `setSizeFunction()` | ⚠️ Use with care | Not safe with concurrent `add()` |
| `setFlushPolicy()` | ⚠️ Use with care | Not safe with concurrent `add()` |

## Performance Notes

- **add()**: O(1) amortized, may trigger O(n) flush
- **Memory usage**: Proportional to batch size
- **Lock contention**: Single mutex per batcher instance
- **Callback execution**: Blocks further additions during callback
