#include "libiotbatch/batcher.hpp"
#include "catch_amalgamated.hpp"
#include <thread>
#include <chrono>
#include <vector>
#include <string>
#include <atomic>

using namespace libiotbatch;

TEST_CASE("Batcher basic functionality", "[batcher]") {
    std::vector<std::string> flushed_items;
    std::atomic<int> flush_count{0};
    
    Batcher<std::string> batcher;
    batcher.setFlushCallback([&](const std::vector<std::string>& items) {
        flushed_items.insert(flushed_items.end(), items.begin(), items.end());
        flush_count++;
    });
    
    SECTION("Add items and manual flush") {
        batcher.add("item1");
        batcher.add("item2");
        
        REQUIRE(batcher.getBufferedCount() == 2);
        REQUIRE(batcher.hasFlushCallback());
        
        batcher.flushNow();
        
        REQUIRE(batcher.getBufferedCount() == 0);
        REQUIRE(flushed_items.size() == 2);
        REQUIRE(flushed_items[0] == "item1");
        REQUIRE(flushed_items[1] == "item2");
        REQUIRE(flush_count == 1);
    }
}

TEST_CASE("Batcher flush on max item count", "[batcher]") {
    std::vector<int> flushed_items;
    std::atomic<int> flush_count{0};
    
    FlushPolicy policy;
    policy.setMaxItems(3);
    
    Batcher<int> batcher(policy);
    batcher.setFlushCallback([&](const std::vector<int>& items) {
        flushed_items.insert(flushed_items.end(), items.begin(), items.end());
        flush_count++;
    });
    
    // Add items - should auto-flush when reaching 3
    batcher.add(1);
    batcher.add(2);
    REQUIRE(batcher.getBufferedCount() == 2);
    
    batcher.add(3); // This should trigger flush
    REQUIRE(batcher.getBufferedCount() == 0);
    REQUIRE(flushed_items.size() == 3);
    REQUIRE(flush_count == 1);
}

TEST_CASE("Batcher flush on max byte size", "[batcher]") {
    std::vector<std::string> flushed_items;
    std::atomic<int> flush_count{0};
    
    FlushPolicy policy;
    policy.setMaxBytes(20); // Small limit for testing
    
    Batcher<std::string> batcher(policy);
    batcher.setSizeFunction([](const std::string& s) { return s.length(); });
    batcher.setFlushCallback([&](const std::vector<std::string>& items) {
        flushed_items.insert(flushed_items.end(), items.begin(), items.end());
        flush_count++;
    });
    
    batcher.add("short"); // 5 bytes
    batcher.add("medium_string"); // 13 bytes = 18 total
    REQUIRE(batcher.getBufferedCount() == 2);
    
    batcher.add("trigger"); // 7 bytes = 25 total, should trigger flush
    REQUIRE(batcher.getBufferedCount() == 0);
    REQUIRE(flush_count == 1);
}

TEST_CASE("Batcher flush on timeout", "[batcher]") {
    std::vector<std::string> flushed_items;
    std::atomic<int> flush_count{0};
    
    FlushPolicy policy;
    policy.setMaxInterval(std::chrono::milliseconds(100));
    
    Batcher<std::string> batcher(policy);
    batcher.setFlushCallback([&](const std::vector<std::string>& items) {
        flushed_items.insert(flushed_items.end(), items.begin(), items.end());
        flush_count++;
    });
    
    batcher.start(); // Start timer thread
    
    batcher.add("item1");
    REQUIRE(batcher.getBufferedCount() == 1);
    
    // Wait for timeout flush
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    
    REQUIRE(batcher.getBufferedCount() == 0);
    REQUIRE(flush_count >= 1);
    
    batcher.stop();
}

TEST_CASE("Batcher thread safety", "[batcher]") {
    std::vector<int> flushed_items;
    std::mutex flushed_mutex;
    std::atomic<int> flush_count{0};
    
    FlushPolicy policy;
    policy.setMaxItems(10);
    
    Batcher<int> batcher(policy);
    batcher.setFlushCallback([&](const std::vector<int>& items) {
        std::lock_guard<std::mutex> lock(flushed_mutex);
        flushed_items.insert(flushed_items.end(), items.begin(), items.end());
        flush_count++;
    });
    
    // Start multiple threads adding items concurrently
    std::vector<std::thread> threads;
    constexpr int num_threads = 4;
    constexpr int items_per_thread = 25;
    
    for (int t = 0; t < num_threads; ++t) {
        threads.emplace_back([&, t]() {
            for (int i = 0; i < items_per_thread; ++i) {
                batcher.add(t * items_per_thread + i);
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    // Flush any remaining items
    batcher.flushNow();
    
    // Verify all items were flushed
    std::lock_guard<std::mutex> lock(flushed_mutex);
    REQUIRE(flushed_items.size() == num_threads * items_per_thread);
    REQUIRE(flush_count >= (num_threads * items_per_thread) / 10);
}

TEST_CASE("Batcher move semantics", "[batcher]") {
    std::vector<std::string> flushed_items;
    
    Batcher<std::string> batcher;
    batcher.setFlushCallback([&](const std::vector<std::string>& items) {
        flushed_items.insert(flushed_items.end(), items.begin(), items.end());
    });
    
    std::string item = "movable_item";
    batcher.add(std::move(item));
    
    REQUIRE(batcher.getBufferedCount() == 1);
    REQUIRE(item.empty()); // String should be moved
    
    batcher.flushNow();
    REQUIRE(flushed_items[0] == "movable_item");
}
