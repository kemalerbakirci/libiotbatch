#include "libiotbatch/batcher.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

using namespace libiotbatch;

int main() {
    std::cout << "=== libiotbatch Basic Usage Example ===\n\n";
    
    // Configure flush policy
    FlushPolicy policy;
    policy.setMaxItems(5);                             // Flush every 5 items
    policy.setMaxBytes(1024);                          // Flush at 1KB
    policy.setMaxInterval(std::chrono::seconds(3));    // Flush every 3 seconds
    
    // Create batcher
    Batcher<std::string> batcher(policy);
    
    // Set flush callback
    batcher.setFlushCallback([](const std::vector<std::string>& batch) {
        std::cout << "📦 Flushing batch of " << batch.size() << " items:\n";
        for (size_t i = 0; i < batch.size(); ++i) {
            std::cout << "  " << (i+1) << ". " << batch[i] << "\n";
        }
        std::cout << std::endl;
    });
    
    // Configure custom size calculation for strings
    batcher.setSizeFunction([](const std::string& s) { 
        return s.length(); 
    });
    
    // Start background timer for time-based flushing
    std::cout << "Starting batcher with timer-based flushing...\n\n";
    batcher.start();
    
    // Add some data
    std::cout << "Adding items to batcher:\n";
    
    for (int i = 1; i <= 12; ++i) {
        std::string item = "Item " + std::to_string(i) + " - some data content";
        std::cout << "➕ Adding: " << item << " (buffered: " << batcher.getBufferedCount() << ")\n";
        batcher.add(item);
        
        // Add delay to see time-based flushing in action
        std::this_thread::sleep_for(std::chrono::milliseconds(800));
    }
    
    std::cout << "\n⏰ Waiting to demonstrate time-based flush...\n";
    std::this_thread::sleep_for(std::chrono::seconds(4));
    
    std::cout << "🔧 Manual flush of remaining items:\n";
    batcher.flushNow();
    
    std::cout << "\n🛑 Stopping batcher...\n";
    batcher.stop();
    
    std::cout << "✅ Example completed!\n";
    
    return 0;
}
