# Usage Guide

This guide provides detailed examples of how to use libiotbatch in various scenarios.

## Basic Usage

### Setting Up a Batcher

```cpp
#include "libiotbatch/batcher.hpp"
using namespace libiotbatch;

// Create a flush policy
FlushPolicy policy;
policy.setMaxItems(50);                             // Flush every 50 items
policy.setMaxBytes(64 * 1024);                      // Flush at 64KB
policy.setMaxInterval(std::chrono::seconds(10));    // Flush every 10 seconds

// Create batcher with policy
Batcher<std::string> batcher(policy);
```

### Configuring Callbacks

```cpp
// Set flush callback - called when batch is ready
batcher.setFlushCallback([](const std::vector<std::string>& batch) {
    std::cout << "Processing batch of " << batch.size() << " items\n";
    
    // Example: Send to REST API
    sendToApi(batch);
    
    // Example: Write to database
    writeToDatabase(batch);
    
    // Example: Write to file
    writeToFile(batch);
});

// Set custom size function for accurate byte calculations
batcher.setSizeFunction([](const std::string& item) {
    return item.length() + sizeof(std::string); // Account for string overhead
});
```

## IoT Telemetry Example

Perfect for collecting sensor data and sending in batches:

```cpp
#include "libiotbatch/batcher.hpp"
#include <json/json.h>  // Example JSON library
#include <curl/curl.h>  // Example HTTP client

struct TelemetryData {
    std::string device_id;
    std::string metric_name;
    double value;
    std::chrono::system_clock::time_point timestamp;
    
    // Convert to JSON for transmission
    std::string toJson() const {
        Json::Value json;
        json["device_id"] = device_id;
        json["metric"] = metric_name;
        json["value"] = value;
        json["timestamp"] = std::chrono::duration_cast<std::chrono::milliseconds>(
            timestamp.time_since_epoch()).count();
        return Json::writeString(Json::StreamWriterBuilder{}, json);
    }
};

class TelemetryCollector {
private:
    Batcher<TelemetryData> batcher_;
    std::string api_endpoint_;
    
public:
    TelemetryCollector(const std::string& endpoint) : api_endpoint_(endpoint) {
        // Configure for IoT scenarios
        FlushPolicy policy;
        policy.setMaxItems(100);                        // Batch up to 100 readings
        policy.setMaxBytes(1024 * 1024);                // 1MB max batch size
        policy.setMaxInterval(std::chrono::seconds(30)); // Send every 30 seconds
        
        batcher_.setFlushPolicy(policy);
        batcher_.setFlushCallback([this](const std::vector<TelemetryData>& batch) {
            sendTelemetryBatch(batch);
        });
        
        // Custom size calculation
        batcher_.setSizeFunction([](const TelemetryData& data) {
            return data.toJson().length();
        });
        
        batcher_.start(); // Enable time-based flushing
    }
    
    void addReading(const std::string& device_id, 
                   const std::string& metric, 
                   double value) {
        TelemetryData data{
            device_id, 
            metric, 
            value, 
            std::chrono::system_clock::now()
        };
        batcher_.add(std::move(data));
    }
    
    void shutdown() {
        batcher_.stop();
        batcher_.flushNow(); // Send any remaining data
    }
    
private:
    void sendTelemetryBatch(const std::vector<TelemetryData>& batch) {
        // Convert batch to JSON array
        Json::Value json_array(Json::arrayValue);
        for (const auto& data : batch) {
            Json::Value item;
            Json::Reader reader;
            reader.parse(data.toJson(), item);
            json_array.append(item);
        }
        
        std::string payload = Json::writeString(Json::StreamWriterBuilder{}, json_array);
        
        // Send HTTP POST
        CURL* curl = curl_easy_init();
        if (curl) {
            curl_easy_setopt(curl, CURLOPT_URL, api_endpoint_.c_str());
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload.c_str());
            curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, payload.length());
            
            struct curl_slist* headers = nullptr;
            headers = curl_slist_append(headers, "Content-Type: application/json");
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
            
            CURLcode res = curl_easy_perform(curl);
            if (res != CURLE_OK) {
                std::cerr << "Failed to send telemetry: " << curl_easy_strerror(res) << std::endl;
            }
            
            curl_slist_free_all(headers);
            curl_easy_cleanup(curl);
        }
    }
};

// Usage
int main() {
    TelemetryCollector collector("https://api.example.com/telemetry");
    
    // Simulate sensor readings
    for (int i = 0; i < 1000; ++i) {
        collector.addReading("sensor_001", "temperature", 20.5 + (i % 10));
        collector.addReading("sensor_001", "humidity", 45.0 + (i % 20));
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    collector.shutdown();
    return 0;
}
```

## Log Aggregation Example

Batch log entries for efficient processing:

```cpp
#include "libiotbatch/batcher.hpp"
#include <fstream>
#include <sstream>

enum class LogLevel { DEBUG, INFO, WARN, ERROR };

struct LogEntry {
    LogLevel level;
    std::string message;
    std::string component;
    std::chrono::system_clock::time_point timestamp;
    
    std::string format() const {
        std::ostringstream oss;
        oss << "[" << std::chrono::duration_cast<std::chrono::milliseconds>(
                timestamp.time_since_epoch()).count() << "] ";
        oss << "[" << component << "] ";
        
        switch (level) {
            case LogLevel::DEBUG: oss << "DEBUG"; break;
            case LogLevel::INFO:  oss << "INFO "; break;
            case LogLevel::WARN:  oss << "WARN "; break;
            case LogLevel::ERROR: oss << "ERROR"; break;
        }
        
        oss << ": " << message;
        return oss.str();
    }
};

class BatchLogger {
private:
    Batcher<LogEntry> batcher_;
    std::string log_file_;
    
public:
    BatchLogger(const std::string& filename) : log_file_(filename) {
        FlushPolicy policy;
        policy.setMaxItems(50);                          // Batch 50 log entries
        policy.setMaxInterval(std::chrono::seconds(5));  // Flush every 5 seconds
        
        batcher_.setFlushPolicy(policy);
        batcher_.setFlushCallback([this](const std::vector<LogEntry>& batch) {
            writeBatch(batch);
        });
        
        batcher_.start();
    }
    
    void log(LogLevel level, const std::string& component, const std::string& message) {
        LogEntry entry{level, message, component, std::chrono::system_clock::now()};
        batcher_.add(std::move(entry));
    }
    
    void debug(const std::string& component, const std::string& message) {
        log(LogLevel::DEBUG, component, message);
    }
    
    void info(const std::string& component, const std::string& message) {
        log(LogLevel::INFO, component, message);
    }
    
    void warn(const std::string& component, const std::string& message) {
        log(LogLevel::WARN, component, message);
    }
    
    void error(const std::string& component, const std::string& message) {
        log(LogLevel::ERROR, component, message);
    }
    
    ~BatchLogger() {
        batcher_.stop();
        batcher_.flushNow();
    }
    
private:
    void writeBatch(const std::vector<LogEntry>& batch) {
        std::ofstream file(log_file_, std::ios::app);
        if (file.is_open()) {
            for (const auto& entry : batch) {
                file << entry.format() << std::endl;
            }
            file.flush();
        }
    }
};

// Usage
int main() {
    BatchLogger logger("application.log");
    
    logger.info("main", "Application started");
    logger.debug("database", "Connecting to database");
    logger.info("database", "Database connection established");
    logger.warn("cache", "Cache miss rate high: 85%");
    logger.error("network", "Failed to connect to remote service");
    
    // Logs will be batched and written efficiently
    return 0;
}
```

## Thread Safety

libiotbatch is fully thread-safe. Multiple threads can add items concurrently:

```cpp
#include "libiotbatch/batcher.hpp"
#include <thread>
#include <vector>

void threadSafeExample() {
    Batcher<int> batcher;
    std::atomic<int> total_flushed{0};
    
    batcher.setFlushCallback([&](const std::vector<int>& batch) {
        total_flushed += batch.size();
        std::cout << "Flushed " << batch.size() << " items" << std::endl;
    });
    
    FlushPolicy policy;
    policy.setMaxItems(100);
    batcher.setFlushPolicy(policy);
    
    // Start multiple producer threads
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t) {
        threads.emplace_back([&, t]() {
            for (int i = 0; i < 1000; ++i) {
                batcher.add(t * 1000 + i);
            }
        });
    }
    
    // Wait for all threads
    for (auto& thread : threads) {
        thread.join();
    }
    
    batcher.flushNow(); // Flush remaining items
    
    std::cout << "Total items processed: " << total_flushed.load() << std::endl;
}
```

## Advanced Configuration

### Custom Size Functions

For complex data types, provide accurate size calculations:

```cpp
struct ComplexData {
    std::vector<std::string> strings;
    std::map<std::string, int> metadata;
    std::vector<double> values;
};

batcher.setSizeFunction([](const ComplexData& data) -> size_t {
    size_t total = sizeof(ComplexData);
    
    // Calculate string sizes
    for (const auto& str : data.strings) {
        total += str.capacity();
    }
    
    // Calculate map sizes
    for (const auto& pair : data.metadata) {
        total += pair.first.capacity() + sizeof(int);
    }
    
    // Calculate vector size
    total += data.values.capacity() * sizeof(double);
    
    return total;
});
```

### Conditional Flushing

Implement custom logic in flush callbacks:

```cpp
batcher.setFlushCallback([](const std::vector<MyData>& batch) {
    // Only process if we have high-priority items
    bool has_priority = std::any_of(batch.begin(), batch.end(), 
        [](const MyData& item) { return item.priority > 5; });
    
    if (has_priority) {
        processImmediately(batch);
    } else {
        queueForLaterProcessing(batch);
    }
});
```

## Error Handling

Always implement proper error handling in callbacks:

```cpp
batcher.setFlushCallback([](const std::vector<std::string>& batch) {
    try {
        sendToRemoteService(batch);
    } catch (const NetworkException& e) {
        // Retry logic
        std::this_thread::sleep_for(std::chrono::seconds(1));
        try {
            sendToRemoteService(batch);
        } catch (...) {
            // Fallback: save to local storage
            saveToLocalFile(batch);
        }
    } catch (const std::exception& e) {
        std::cerr << "Batch processing error: " << e.what() << std::endl;
        // Log error and continue
    }
});
```
