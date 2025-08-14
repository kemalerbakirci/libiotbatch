# libiotbatch

[![Build Status](https://img.shields.io/badge/build-passing-brightgreen)](https://github.com/your-org/libiotbatch)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Coverage](https://img.shields.io/badge/coverage-95%25-brightgreen)](https://codecov.io/gh/your-org/libiotbatch)

A high-performance C++ library for intelligent data batching with configurable flush policies. Perfect for IoT applications, telemetry systems, and any scenario requiring efficient batch processing with time, size, and count-based triggers.

## Features

- **Smart Batching**: Automatically batch data based on configurable policies
- **Multiple Flush Triggers**: Count-based, size-based, and time-based flush conditions
- **Thread-Safe**: Full thread safety for concurrent data ingestion
- **Callback-Driven**: Flexible callback system for batch processing
- **Header-Only Templates**: Easy integration with any data type
- **Background Processing**: Optional background timer for time-based flushes
- **Metrics Support**: Built-in metrics collection for monitoring

## Quick Start

```cpp
#include "libiotbatch/batcher.hpp"
#include <iostream>
#include <string>

using namespace libiotbatch;

int main() {
    // Configure flush policy
    FlushPolicy policy;
    policy.setMaxItems(100);                           // Flush every 100 items
    policy.setMaxBytes(1024 * 1024);                   // Flush at 1MB
    policy.setMaxInterval(std::chrono::seconds(30));   // Flush every 30 seconds
    
    // Create batcher
    Batcher<std::string> batcher(policy);
    
    // Set flush callback
    batcher.setFlushCallback([](const std::vector<std::string>& batch) {
        std::cout << "Flushing batch of " << batch.size() << " items" << std::endl;
        // Send batch to server, database, etc.
        for (const auto& item : batch) {
            std::cout << "  - " << item << std::endl;
        }
    });
    
    // Configure custom size calculation for strings
    batcher.setSizeFunction([](const std::string& s) { 
        return s.length(); 
    });
    
    // Start background timer for time-based flushes
    batcher.start();
    
    // Add data
    batcher.add("telemetry data 1");
    batcher.add("telemetry data 2");
    batcher.add("telemetry data 3");
    
    // Manual flush if needed
    batcher.flushNow();
    
    // Stop background processing
    batcher.stop();
    
    return 0;
}
```

## Build Instructions

### Prerequisites

- C++17 compatible compiler (GCC 7+, Clang 6+, MSVC 2019+)
- CMake 3.10+
- Catch2 (for tests, optional)

### Building

```bash
git clone https://github.com/your-org/libiotbatch.git
cd libiotbatch
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### Running Tests

```bash
cd build
./tests/test_libiotbatch
```

## Integration

### CMake

Add to your `CMakeLists.txt`:

```cmake
find_package(libiotbatch REQUIRED)
target_link_libraries(your_target libiotbatch::libiotbatch)
```

### Manual Integration

Simply copy the `include/libiotbatch/` directory to your project and include the headers:

```cpp
#include "libiotbatch/batcher.hpp"
#include "libiotbatch/flush_policy.hpp"
#include "libiotbatch/thread_loop.hpp"
```

## Use Cases

- **IoT Telemetry**: Batch sensor readings before transmission
- **Log Aggregation**: Collect log entries and flush in batches
- **Analytics Events**: Buffer user events for batch processing
- **Database Writes**: Batch insert operations for better performance
- **Network Optimization**: Reduce network calls by batching requests

## Performance

- **Zero-copy**: Move semantics supported for efficient data handling
- **Lock-free metrics**: Atomic counters for performance monitoring
- **Configurable threading**: Optional background processing
- **Memory efficient**: Minimal overhead per batch operation

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Contributing

1. Fork the repository
2. Create your feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add some amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

## Support

- Documentation: [docs/](docs/)
- Issues: [GitHub Issues](https://github.com/your-org/libiotbatch/issues)
- Discussions: [GitHub Discussions](https://github.com/your-org/libiotbatch/discussions)
